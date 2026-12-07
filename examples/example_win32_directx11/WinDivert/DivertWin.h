#include <mutex>
#include "WinDivert.h"
#include <iphlpapi.h>
#include <psapi.h>
#include <deque>
#include <array>

static const std::vector<const char*> gAllowApps = {
    "Discord.exe", "discord.exe",
    "TikTok LIVE Studio.exe", "tiktok live studio.exe", "TikTokLiveStudio.exe", "CD - Team.exe", "cd - team.exe"
};

static DWORD GetPidByLocalUdpPort(uint16_t localPort) {
    DWORD size = 0;
    if (GetExtendedUdpTable(nullptr, &size, FALSE, AF_INET, UDP_TABLE_OWNER_PID, 0) != ERROR_INSUFFICIENT_BUFFER)
        return 0;
    PMIB_UDPTABLE_OWNER_PID t = (PMIB_UDPTABLE_OWNER_PID)HeapAlloc(GetProcessHeap(), 0, size);
    if (!t) return 0;
    DWORD pid = 0;
    if (GetExtendedUdpTable(t, &size, FALSE, AF_INET, UDP_TABLE_OWNER_PID, 0) == NO_ERROR) {
        for (DWORD i = 0; i < t->dwNumEntries; ++i) {
            uint16_t p = ntohs((u_short)t->table[i].dwLocalPort);
            if (p == localPort) { pid = t->table[i].dwOwningPid; break; }
        }
    }
    HeapFree(GetProcessHeap(), 0, t);
    return pid;
}
static std::string GetExeNameFromPid(DWORD pid) {
    if (!pid) return {};
    std::string name;
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, pid);
    if (h) {
        char path[MAX_PATH] = { 0 }; DWORD sz = MAX_PATH;
        if (QueryFullProcessImageNameA(h, 0, path, &sz) && sz > 0) {
            const char* base = strrchr(path, '\\'); name = base ? base + 1 : path;
        }
        else {
            HMODULE m; DWORD cb;
            if (EnumProcessModules(h, &m, sizeof(m), &cb)) {
                char buf[MAX_PATH] = { 0 };
                if (GetModuleBaseNameA(h, m, buf, MAX_PATH) > 0) name = buf;
            }
        }
        CloseHandle(h);
    }
    return name;
}
static bool IsAllowedExe(const std::string& exe) {
    if (exe.empty()) return false;
    for (auto s : gAllowApps) if (_stricmp(s, exe.c_str()) == 0) return true;
    return false;
}
static bool ParseUDP(const char* pkt, UINT len, bool inbound, uint16_t& outLocalPort /*Dst si inbound*/)
{
    if (len < 1) return false;
    const unsigned ver = (unsigned(pkt[0]) >> 4) & 0xF;

    if (ver == 4) {
        if (len < sizeof(WINDIVERT_IPHDR)) return false;
        const WINDIVERT_IPHDR* ip4 = (const WINDIVERT_IPHDR*)pkt;
        if (ip4->Protocol != 17) return false;
        const UINT ihl = ip4->HdrLength * 4u;
        if (ihl < 20 || len < ihl + sizeof(WINDIVERT_UDPHDR)) return false;
        const WINDIVERT_UDPHDR* udp = (const WINDIVERT_UDPHDR*)(pkt + ihl);
        uint16_t src = ntohs(udp->SrcPort), dst = ntohs(udp->DstPort);
        outLocalPort = inbound ? dst : src;
        return true;
    }

    if (ver == 6) {
        if (len < sizeof(WINDIVERT_IPV6HDR)) return false;
        const WINDIVERT_IPV6HDR* ip6 = (const WINDIVERT_IPV6HDR*)pkt;
        UINT off = sizeof(WINDIVERT_IPV6HDR);
        UINT8 nh = ip6->NextHdr;

        while (true) {
            if (nh == 17) {
                if (len < off + sizeof(WINDIVERT_UDPHDR)) return false;
                const WINDIVERT_UDPHDR* udp = (const WINDIVERT_UDPHDR*)(pkt + off);
                uint16_t src = ntohs(udp->SrcPort), dst = ntohs(udp->DstPort);
                outLocalPort = inbound ? dst : src;
                return true;
            }
            if (nh == 0 || nh == 43 || nh == 44 || nh == 60) {
                if (len < off + 2) return false;
                const UINT8* ext = (const UINT8*)(pkt + off);
                UINT8 next = ext[0];
                UINT extLen = (ext[1] + 1u) * 8u;
                if (extLen == 0 || len < off + extLen) return false;
                nh = next;
                off += extLen;
                continue;
            }
            return false;
        }
    }

    return false;
}



// ThreadGhostLag
std::atomic<bool> GhostLagHR = false;
HANDLE GhostHR = nullptr;
DWORD WINAPI ThreadGhostLag(LPVOID)
{
    GhostHR = WinDivertOpen("outbound and udp.PayloadLength >= 50 and udp.PayloadLength <= 300", WINDIVERT_LAYER_NETWORK, 0, 0);

    if (GhostHR == INVALID_HANDLE_VALUE) {
        MessageBoxA(0, "Error al iniciar GhostLag", "GhostLag", MB_ICONERROR);
        return 1;
    }

    char packet[0xFFFF];
    UINT packetLen;
    WINDIVERT_ADDRESS addr;

    while (GhostLagHR) {
        if (!WinDivertRecv(GhostHR, packet, sizeof(packet), &packetLen, &addr)) {
            Sleep(1);
            continue;
        }

        uint16_t localPort = 0;
        if (!ParseUDP(packet, packetLen, !addr.Outbound, localPort)) {
            WinDivertSend(GhostHR, packet, packetLen, NULL, &addr);
            continue;
        }

        DWORD pid = GetPidByLocalUdpPort(localPort);
        std::string exe = GetExeNameFromPid(pid);

        if (IsAllowedExe(exe)) {
            WinDivertSend(GhostHR, packet, packetLen, NULL, &addr);
            continue;
        }
    }

    WinDivertClose(GhostHR);
    GhostHR = nullptr;
    return 0;
}

// ThreadFreeze
HANDLE hDivertHandle = nullptr;
std::atomic<bool> shouldFreeze = false;
DWORD WINAPI ThreadFreeze(LPVOID) {
    constexpr const char* DIVERT_FILTER = "((udp.PayloadLength >= 81 and inbound) or (outbound and udp.PayloadLength >= 50 and udp.PayloadLength <= 150)) and not udp.DstPort == 53 and not udp.DstPort == 123";

    hDivertHandle = WinDivertOpen(DIVERT_FILTER, WINDIVERT_LAYER_NETWORK, 0, 0);
    if (hDivertHandle == INVALID_HANDLE_VALUE) {
        MessageBoxA(nullptr, "No se pudo abrir WinDivert", "FreezeThread", MB_ICONERROR | MB_OK);
        return 1;
    }

    std::array<char, 0xFFFF> buf;
    UINT bufLen;
    WINDIVERT_ADDRESS divertAddr{};

    while (shouldFreeze.load()) {
        if (!WinDivertRecv(hDivertHandle, buf.data(), (UINT)buf.size(), &bufLen, &divertAddr)) {
            Sleep(1); // evita CPU 100%
            continue;
        }

        uint16_t localPort = 0;
        if (!ParseUDP(buf.data(), bufLen, /*inbound=*/true, localPort)) {
            WinDivertSend(hDivertHandle, buf.data(), bufLen, nullptr, &divertAddr);
            continue;
        }

        DWORD pid = GetPidByLocalUdpPort(localPort);
        std::string exe = GetExeNameFromPid(pid);

        if (IsAllowedExe(exe)) {
            WinDivertSend(hDivertHandle, buf.data(), bufLen, nullptr, &divertAddr);
            continue;
        }

        Sleep(1);
    }

    WinDivertClose(hDivertHandle);
    hDivertHandle = nullptr;
    return 0;
}

std::atomic<bool> AutoFreeze = false;
DWORD WINAPI ThreadFreezeAuto(LPVOID) {
    constexpr const char* DIVERT_FILTER =
        "inbound and udp.PayloadLength >= 48";

    hDivertHandle = WinDivertOpen(DIVERT_FILTER, WINDIVERT_LAYER_NETWORK, 0, 0);
    if (hDivertHandle == INVALID_HANDLE_VALUE) {
        MessageBoxA(nullptr, "No se pudo abrir WinDivert", "FreezeThread", MB_ICONERROR | MB_OK);
        return 1;
    }

    std::array<char, 0xFFFF> buf;
    UINT bufLen;
    WINDIVERT_ADDRESS divertAddr{};

    while (AutoFreeze.load()) {
        if (!WinDivertRecv(hDivertHandle, buf.data(), (UINT)buf.size(), &bufLen, &divertAddr)) {
            Sleep(1); // evita CPU 100%
            continue;
        }

        uint16_t localPort = 0;
        if (!ParseUDP(buf.data(), bufLen, /*inbound=*/true, localPort)) {
            WinDivertSend(hDivertHandle, buf.data(), bufLen, nullptr, &divertAddr);
            continue;
        }

        DWORD pid = GetPidByLocalUdpPort(localPort);
        std::string exe = GetExeNameFromPid(pid);

        if (IsAllowedExe(exe)) {
            WinDivertSend(hDivertHandle, buf.data(), bufLen, nullptr, &divertAddr);
            continue;
        }

        Sleep(1);
    }

    WinDivertClose(hDivertHandle);
    hDivertHandle = nullptr;
    return 0;
}

// TELEPORT INFINITO

#define FILTER_TP_MODE "outbound and udp.PayloadLength >= 50 and udp.PayloadLength <= 300"

HANDLE hTpCapture = nullptr;
std::thread tpThreadCapture;
std::atomic<bool> tpCaptureRunning(false);
std::atomic<bool> tpModeActive(false);

std::mutex tpMutexPackets;
std::vector<std::pair<std::vector<char>, WINDIVERT_ADDRESS>> tpStoredPackets;

void TpCaptureLoop()
{
    hTpCapture = WinDivertOpen(FILTER_TP_MODE, WINDIVERT_LAYER_NETWORK, 0, 0);
    if (hTpCapture == INVALID_HANDLE_VALUE)
    {
        MessageBoxA(0, "Error al iniciar WinDivert (Teleport)", "Teleport", MB_ICONERROR);
        return;
    }

    char packet[0xFFFF];
    UINT packetLen;
    WINDIVERT_ADDRESS addr;

    while (tpCaptureRunning)
    {
        if (!WinDivertRecv(hTpCapture, packet, sizeof(packet), &packetLen, &addr))
            continue;

        if (addr.Outbound)
        {
            uint16_t localPort = 0;
            if (ParseUDP(packet, packetLen, /*inbound=*/false, localPort))
            {
                DWORD pid = GetPidByLocalUdpPort(localPort);
                std::string exe = GetExeNameFromPid(pid);

                if (IsAllowedExe(exe))
                {
                    WinDivertSend(hTpCapture, packet, packetLen, NULL, &addr);
                    continue;
                }
            }
            else
            {
                WinDivertSend(hTpCapture, packet, packetLen, NULL, &addr);
                continue;
            }
        }

        if (tpModeActive && addr.Outbound)
        {
            std::lock_guard<std::mutex> lock(tpMutexPackets);
            tpStoredPackets.emplace_back(std::vector<char>(packet, packet + packetLen), addr);
            continue;
        }

        WinDivertSend(hTpCapture, packet, packetLen, NULL, &addr);
    }

    WinDivertClose(hTpCapture);
    hTpCapture = nullptr;
}

void TpStart()
{
    if (!tpThreadCapture.joinable())
    {
        tpCaptureRunning = true;
        tpThreadCapture = std::thread(TpCaptureLoop);
    }
    {
        std::lock_guard<std::mutex> lock(tpMutexPackets);
        tpStoredPackets.clear();
    }
    tpModeActive = true;
}

void TpStop()
{
    tpModeActive = false;

    std::thread tpReplayThread([]()
        {
            std::vector<std::pair<std::vector<char>, WINDIVERT_ADDRESS>> toReplay;
            {
                std::lock_guard<std::mutex> lock(tpMutexPackets);
                toReplay.swap(tpStoredPackets);
            }

            if (toReplay.empty())
                return;

            HANDLE hTpSend = WinDivertOpen("outbound", WINDIVERT_LAYER_NETWORK, 0, 0);
            if (hTpSend == INVALID_HANDLE_VALUE)
                return;

            const size_t burstSize = 80;               // Igual que Python
            const auto delayBetweenBursts = std::chrono::milliseconds(1);
            const auto delayBetweenPackets = std::chrono::microseconds(7300); // 0.0073s

            // Python salta primeros 5 paquetes → si quieres igual:
            size_t startIndex = (toReplay.size() > 5) ? 5 : 0;

            for (size_t i = startIndex; i < toReplay.size(); i += burstSize)
            {
                //size_t end = std::min(i + burstSize, toReplay.size());
                size_t end = (i + burstSize < toReplay.size()) ? (i + burstSize) : toReplay.size();

                for (size_t j = i; j < end; j++)
                {
                    if (WinDivertSend(hTpSend,
                        toReplay[j].first.data(),
                        (UINT)toReplay[j].first.size(),
                        NULL,
                        &toReplay[j].second))
                    {
                        // Aquí subirías tus contadores PacketsSent y BytesSent
                    }
                    std::this_thread::sleep_for(delayBetweenPackets);
                }
                std::this_thread::sleep_for(delayBetweenBursts);
            }

            WinDivertClose(hTpSend);

        });

    tpReplayThread.detach();
}

#define FILTER_UNIFIED_SPECTER "outbound and udp and ((udp.PayloadLength >= 50 and udp.PayloadLength <= 300) or (udp.PayloadLength >= 25 and udp.PayloadLength <= 49) or (udp.PayloadLength >= 151 and udp.PayloadLength <= 200))"

std::atomic<bool> SpecterActive = false;
std::atomic<bool> SpecterVisible = false;

HANDLE hSpecterUnifiedControl = nullptr;
std::atomic<bool> SpecterUnifiedControlRunning = false;

std::deque<std::vector<char>> packetBufferSpecter_Dmg;
std::deque<WINDIVERT_ADDRESS> addrBufferSpecter_Dmg;
std::mutex bufferMutexSpecter_Dmg;

DWORD WINAPI ThreadSpecterUnifiedControl(LPVOID) {
    SpecterUnifiedControlRunning = true;
    hSpecterUnifiedControl = WinDivertOpen(FILTER_UNIFIED_SPECTER, WINDIVERT_LAYER_NETWORK, 0, 0);
    if (hSpecterUnifiedControl == INVALID_HANDLE_VALUE) {
        SpecterUnifiedControlRunning = false;
        return 1;
    }

    char packet[0xFFFF];
    UINT packetLen;
    WINDIVERT_ADDRESS addr;
    UINT addrLen = sizeof(addr);

    auto lastFlushTime = std::chrono::high_resolution_clock::now();
    const int flushIntervalMs = 50;

    while (SpecterActive) {
        if (WinDivertRecvEx(hSpecterUnifiedControl, packet, sizeof(packet), &packetLen, 0, &addr, &addrLen, NULL))
        {
            bool packetHandled = false;

            if (SpecterVisible) {
                if ((packetLen >= 25 && packetLen <= 49) || (packetLen >= 151 && packetLen <= 200)) {

                    std::lock_guard<std::mutex> lk(bufferMutexSpecter_Dmg);
                    packetBufferSpecter_Dmg.emplace_back(packet, packet + packetLen);
                    addrBufferSpecter_Dmg.push_back(addr);
                    packetHandled = true;
                }
                else if (packetLen >= 50 && packetLen <= 300)
                {
                    packetHandled = true;
                }
            }
            if (!packetHandled) {
                WinDivertSend(hSpecterUnifiedControl, packet, packetLen, nullptr, &addr);
            }
        }

        auto currentTime = std::chrono::high_resolution_clock::now();
        auto elapsedTime = std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - lastFlushTime).count();
        if (elapsedTime >= flushIntervalMs) {
            std::lock_guard<std::mutex> lk(bufferMutexSpecter_Dmg);
            size_t packetsToRelease = std::min<size_t>(5, packetBufferSpecter_Dmg.size());

            for (size_t i = 0; i < packetsToRelease; ++i) {
                WinDivertSend(hSpecterUnifiedControl,
                    packetBufferSpecter_Dmg.front().data(),
                    (UINT)packetBufferSpecter_Dmg.front().size(),
                    nullptr,
                    &addrBufferSpecter_Dmg.front());
                packetBufferSpecter_Dmg.pop_front();
                addrBufferSpecter_Dmg.pop_front();
            }
            lastFlushTime = std::chrono::high_resolution_clock::now();
        }
    }
    {
        std::lock_guard<std::mutex> lk(bufferMutexSpecter_Dmg);
        while (!packetBufferSpecter_Dmg.empty()) {
            auto& pkt = packetBufferSpecter_Dmg.front();
            auto& adr = addrBufferSpecter_Dmg.front();
            WinDivertSend(hSpecterUnifiedControl, pkt.data(), (UINT)pkt.size(), nullptr, &adr);
            packetBufferSpecter_Dmg.pop_front();
            addrBufferSpecter_Dmg.pop_front();
        }
    }
    WinDivertClose(hSpecterUnifiedControl);
    hSpecterUnifiedControl = nullptr;
    SpecterUnifiedControlRunning = false;
    return 0;
}