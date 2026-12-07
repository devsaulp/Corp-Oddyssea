#define IMGUI_DEFINE_MATH_OPERATORS
#define _CRT_SECURE_NO_WARNINGS
#define _WINSOCK_DEPRECATED_NO_WARNINGS

// clang-format off
// 1. Red (DEBE IR PRIMERO)
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

// 2. Windows y Sistema (Orden crítico)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <d3d11.h>
#include <tchar.h>
#include <dwmapi.h>
#include <tlhelp32.h> // Procesos (Snapshot)
#include <shlobj.h>

// 3. Librerías Estándar de C++
#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <algorithm>
#include <functional>
#include <random>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <cstdlib>
#include <thread>

// 4. ImGui Core y Backend
#include "imgui.h"
#include "imgui_internal.h" // Necesario para algunas funciones de 'edited'
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"

// 5. Tus archivos de cabecera (Locales)
#include "imgui_edited.hpp"
#include "font.h"
#include "textures.h"
#include "FreeFiresIcon.h"
#include "FuncionesVynx.h"

NotificationSystem notificationSystem;

#include "MenuChams/ChamsHx.h"
// 8. Discord RPC
#include "Discord/src/discord_rpc.h"

// 6. Seguridad y Autenticación
#include "Auth/auth.hpp"
#include "Auth/Encrypter.h"
#include "KeyauthApp.h"
#include "DiscordRpc.h"

// 7. Drivers y Red (FakeLag)
#include "FakeLag/windivert.h"
#include "WinDivert/DivertWin.h"
#include "FakeLag/FakeLag.h"
#include "FakeLag/AimLag.h"

// 9. Esp y Game Logic
#include "Esp/Weapons.h"
#include "Esp/HD-Player.h"
#include "Esp/EspGame.h"
#include "Keybind.h"
// clang-format on

// Definiciones de variables globales de configuración
bool Aimlock = false;
float DisRage = 100.0f;
float FovIA = 50.0f;
ImVec4 lineColorEnemy = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
bool ScopeSniperEnable = false;
int SelectBoneAI = 0;
bool bSpinbotActive = false;
bool Flywall = false;
bool hasAscended = false;
float lockedY = 0.0f;

// Variables adicionales para Keybind.h y main.cpp
std::string nameop = "";
bool TptoplayerActivate = false;
bool GhostLagActivate = false;
int AimbotMode = 0;
const char *AimbotSelected[] = {"Legit", "Rage", "Silent"};
bool AimbotStatus = false;
int AimbotKey = 0;
bool AimbotActive = false;
bool g_isInMatch = false;
int Cameraleft = 0;
bool SpeedHackEnable = false;
float SpeedHackScale = 1.5f;
bool CamFovEnable = false;
float CamFovOffset = 15.0f;
float CamBackOffset = 0.0f;
bool CamLeftActive = false;
bool MouseAimEnable = false;
float MouseAimSmooth = 4.5f;
int MouseAimKey = 0;
int ExtAimBone = 0;
const char *ExtAimBones[] = {"Cabeza", "Cuello", "Pecho"};
int ExtAimTrigger = 0;
const char *ExtAimTriggers[] = {"Ambos (LMB/RMB)", "Disparar (LMB)",
                                "Apuntar (RMB)", "Siempre Activo"};
bool ExtAimVisCheck = false;
bool ExtAimIgnoreKnocked = true;
float FlyHeightOffset = 1.5f;
bool TeleportV2Enable = false;
int TeleportV2Key = 0;
float TeleportV2Speed = 4.0f;
bool BrutalSilentEnable = false;
int BrutalSilentKey = 0;
int BrutalSilentHeadRate = 100;
bool BrutalSilentLead = true;
bool BrutalSilentAggressive = false;
bool ComboSilentTpEnable = false;
int ComboSilentTpKey = 0;
int ComboSilentTpMode = 0;
const char *ComboSilentTpModes[] = {"Dash + Silent", "Snap Enemy + Silent"};
bool ComboSilentLagEnable = false;
int ComboSilentLagKey = 0;
int ComboLagMode = 0;
const char *ComboLagModes[] = {"AimLag (100ms)", "Freeze Inbound",
                               "FakeLag Bidir"};
float ComboLagMaxSec = 1.5f;

// Screenshot & Dump Features (ARM64 v2.120.1)
float RecoilPercent = 100.0f;
bool AimOnFire = true;
bool AimOnScope = true;
bool AimStickyLock = false;
bool AttrWeapon2Plus = false;
bool SkylerInfinitEnable = false;
bool BackJumpEnable = false;
bool FreezeCamEnable = false;
bool QuickSwitchEnable = false;
bool NoRecoilV1Flags = false;
bool NoRecoilV2Floats = false;
bool NoRecoilV4AntiKick = false;
bool NoRecoilV5Curves = false;
bool NightModeDumpEnable = false;
bool QuickSwitchAwmEnable = false;
bool SniperScopeDumpEnable = false;

#pragma comment(lib, "Iphlpapi.lib")
#pragma comment(lib, "urlmon.lib")
#pragma comment(lib, "winmm.lib")

namespace texture {

ID3D11ShaderResourceView *ragebot = nullptr;
ID3D11ShaderResourceView *legitbot = nullptr;
ID3D11ShaderResourceView *visuals = nullptr;
ID3D11ShaderResourceView *misc = nullptr;
ID3D11ShaderResourceView *world = nullptr;
ID3D11ShaderResourceView *settings = nullptr;

ID3D11ShaderResourceView *FreeFireN = nullptr;
ID3D11ShaderResourceView *FreeFireM = nullptr;
ID3D11ShaderResourceView *FreeFireX86 = nullptr;

ID3D11ShaderResourceView *OddysseaLogo = nullptr;
} // namespace texture

static ID3D11Device *g_pd3dDevice = nullptr;
static ID3D11DeviceContext *g_pd3dDeviceContext = nullptr;
static IDXGISwapChain *g_pSwapChain = nullptr;
static UINT g_ResizeWidth = 0, g_ResizeHeight = 0;
static ID3D11RenderTargetView *g_mainRenderTargetView = nullptr;

bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
HWND hwnd;

void ToggleClickability(bool clickable) {
  // Obtenemos los estilos extendidos actuales
  LONG_PTR exStyle = GetWindowLongPtr(hwnd, GWL_EXSTYLE);

  if (clickable) {
    // Quitamos la transparencia para que reciba clicks
    // Mantenemos WS_EX_LAYERED para que el overlay siga siendo transparente
    // visualmente
    exStyle &= ~WS_EX_TRANSPARENT;
  } else {
    // Agregamos WS_EX_TRANSPARENT para que los clicks pasen a través
    // Aseguramos que WS_EX_LAYERED esté presente
    exStyle |= (WS_EX_TRANSPARENT | WS_EX_LAYERED);
  }

  // Aplicamos los cambios de estilo
  SetWindowLongPtr(hwnd, GWL_EXSTYLE, exStyle);

  // CRUCIAL: Notificar a Windows que el "frame" cambió para refrescar el
  // comportamiento
  SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
               SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);

  // Opcional: Asegurar que el alpha se mantenga si es una ventana por capas
  SetLayeredWindowAttributes(hwnd, 0, 255, LWA_ALPHA);
}

// int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR
// lpCmdLine, int nCmdShow)
void VynxMain() {
  name.clear();
  ownerid.clear();
  secret.clear();
  version.clear();
  url.clear();
  KeyAuthApp.init();

  static bool isClickable = false;
  if (VyxnMain || VyxnLogin) {
    isClickable = true;
  } else {
    isClickable = false;
  }

  // Aplicar el estado de clickabilidad
  ToggleClickability(isClickable);

  WNDCLASSEX wc = {sizeof(WNDCLASSEX),    CS_CLASSDC, WndProc, 0L,   0L,
                   GetModuleHandle(NULL), NULL,       NULL,    NULL, NULL,
                   _T("ImGui Example"),   NULL};
  ::RegisterClassEx(&wc);
  // Obtener el ancho y alto del monitor actual
  int screenWidth = GetSystemMetrics(SM_CXSCREEN);
  int screenHeight = GetSystemMetrics(SM_CYSCREEN);

  // Ahora usamos esas variables en lugar de los números fijos
  hwnd = ::CreateWindowEx(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, wc.lpszClassName,
                          _T("Dear ImGui DirectX11 Example"), WS_POPUP, 0, 0,
                          screenWidth, screenHeight, // <--- Aquí ya es dinámico
                          NULL, NULL, wc.hInstance, NULL);

  MARGINS margins = {-1};
  ::DwmExtendFrameIntoClientArea(hwnd, &margins);

  if (!CreateDeviceD3D(hwnd)) {
    CleanupDeviceD3D();
    ::UnregisterClassA(wc.lpszClassName, wc.hInstance);
    return;
  }

  ::ShowWindow(hwnd, SW_SHOWDEFAULT);
  ::UpdateWindow(hwnd);

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  (void)io;
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
  io.IniFilename = "C:\\Windows\\System32\\imgui.ini";

  ImFontConfig cfg;
  cfg.FontBuilderFlags = ImGuiFreeTypeBuilderFlags_ForceAutoHint |
                         ImGuiFreeTypeBuilderFlags_LightHinting |
                         ImGuiFreeTypeBuilderFlags_LoadColor |
                         ImGuiFreeTypeBuilderFlags_Bitmap;

  font::inter_medium_widget =
      io.Fonts->AddFontFromMemoryTTF(inter_medium, sizeof(inter_medium), 14.5f,
                                     &cfg, io.Fonts->GetGlyphRangesCyrillic());
  font::inter_medium_small =
      io.Fonts->AddFontFromMemoryTTF(inter_medium, sizeof(inter_medium), 14.f,
                                     &cfg, io.Fonts->GetGlyphRangesCyrillic());
  font::inter_medium_big =
      io.Fonts->AddFontFromMemoryTTF(inter_bold, sizeof(inter_bold), 25.f, &cfg,
                                     io.Fonts->GetGlyphRangesCyrillic());
  font::inter_bold =
      io.Fonts->AddFontFromMemoryTTF(inter_bold, sizeof(inter_bold), 17.f, &cfg,
                                     io.Fonts->GetGlyphRangesCyrillic());
  font::icomoon = io.Fonts->AddFontFromMemoryTTF(
      icomoon, sizeof(icomoon), 17.f, &cfg, io.Fonts->GetGlyphRangesCyrillic());
  font::icomoon_default = io.Fonts->AddFontFromMemoryTTF(
      icomoon, sizeof(icomoon), 20.f, &cfg, io.Fonts->GetGlyphRangesCyrillic());
  font::WeaponsIco = io.Fonts->AddFontFromMemoryTTF(
      WIconsZ, sizeof(WIconsZ), 15.0f, NULL, NULL); // Weapons

  ImGui_ImplWin32_Init(hwnd);
  ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

  ID3DX11ThreadPump *pump{nullptr};

  if (texture::ragebot == nullptr)
    D3DX11CreateShaderResourceViewFromMemory(g_pd3dDevice, ragebot,
                                             sizeof(ragebot), nullptr, pump,
                                             &texture::ragebot, 0);
  if (texture::legitbot == nullptr)
    D3DX11CreateShaderResourceViewFromMemory(g_pd3dDevice, legitbot,
                                             sizeof(legitbot), nullptr, pump,
                                             &texture::legitbot, 0);

  if (texture::visuals == nullptr)
    D3DX11CreateShaderResourceViewFromMemory(g_pd3dDevice, visuals,
                                             sizeof(visuals), nullptr, pump,
                                             &texture::visuals, 0);
  if (texture::misc == nullptr)
    D3DX11CreateShaderResourceViewFromMemory(g_pd3dDevice, misc, sizeof(misc),
                                             nullptr, pump, &texture::misc, 0);
  if (texture::world == nullptr)
    D3DX11CreateShaderResourceViewFromMemory(g_pd3dDevice, world, sizeof(world),
                                             nullptr, pump, &texture::world, 0);
  if (texture::settings == nullptr)
    D3DX11CreateShaderResourceViewFromMemory(g_pd3dDevice, settings,
                                             sizeof(settings), nullptr, pump,
                                             &texture::settings, 0);

  if (texture::FreeFireN == nullptr)
    D3DX11CreateShaderResourceViewFromMemory(g_pd3dDevice, FreeFireN,
                                             sizeof(FreeFireN), nullptr, pump,
                                             &texture::FreeFireN, 0);
  if (texture::FreeFireM == nullptr)
    D3DX11CreateShaderResourceViewFromMemory(g_pd3dDevice, FreeFireM,
                                             sizeof(FreeFireM), nullptr, pump,
                                             &texture::FreeFireM, 0);
  if (texture::FreeFireX86 == nullptr)
    D3DX11CreateShaderResourceViewFromMemory(g_pd3dDevice, FreeFireX86,
                                             sizeof(FreeFireX86), nullptr, pump,
                                             &texture::FreeFireX86, 0);

  ImFont *Nev = io.Fonts->AddFontFromMemoryTTF(
      &Nevan, sizeof Nevan, 20, NULL, io.Fonts->GetGlyphRangesCyrillic());

  bool show_demo_window = true;
  bool show_another_window = false;

  bool done = false;
  while (!done) {
    MSG msg;
    while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
      ::TranslateMessage(&msg);
      ::DispatchMessage(&msg);
      if (msg.message == WM_QUIT)
        done = true;
    }
    if (done)
      break;

    if (g_ResizeWidth != 0 && g_ResizeHeight != 0) {
      CleanupRenderTarget();
      g_pSwapChain->ResizeBuffers(0, g_ResizeWidth, g_ResizeHeight,
                                  DXGI_FORMAT_UNKNOWN, 0);
      g_ResizeWidth = g_ResizeHeight = 0;
      CreateRenderTarget();
    }

    StartFake();
    StartCode();
    if (Cameraleft != 0 && (GetAsyncKeyState(Cameraleft) & 1)) {
      CamLeftActive = !CamLeftActive;
      MemoryLogs =
          CamLeftActive ? "Camera Left - Enabled" : "Camera Left - Disabled";
      notificationSystem.AddNotification(
          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000,
          CamLeftActive ? GetColorU32(c::element::notify::green_status)
                        : GetColorU32(c::element::notify::red_status));
    }
    {
      const ULONGLONG nowTick = GetTickCount64();
      auto handleMatchAimToggle =
          [&](int boundKey, bool &activeFlag, int &lastBoundKey,
              ULONGLONG &bindGraceMs, bool &wasDown, const char *featureName) {
            if (boundKey != lastBoundKey) {
              lastBoundKey = boundKey;
              bindGraceMs = nowTick;
            }
            bool keyDown = (boundKey != 0 && boundKey != VK_LBUTTON &&
                            boundKey != VK_RBUTTON &&
                            (GetAsyncKeyState(boundKey) & 0x8000) != 0);
            if (keyDown && !wasDown && (nowTick - bindGraceMs) > 300ULL) {
              if (!g_isInMatch) {
                activeFlag = false;
                MemoryLogs =
                    std::string(featureName) + ": entra a partida primero!";
                notificationSystem.AddNotification(
                    ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000,
                    GetColorU32(c::element::notify::red_status));
              } else {
                activeFlag = !activeFlag;
                MemoryLogs = std::string(featureName) +
                             (activeFlag ? " - Activado!" : " - Desactivado");
                notificationSystem.AddNotification(
                    ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000,
                    activeFlag ? GetColorU32(c::element::notify::green_status)
                               : GetColorU32(c::element::notify::red_status));
              }
            }
            wasDown = keyDown;
          };

      static int s_lastBoundMouseKey = 0;
      static ULONGLONG s_mouseBindGrace = 0;
      static bool s_wasMouseAimDown = false;
      handleMatchAimToggle(MouseAimKey, MouseAimEnable, s_lastBoundMouseKey,
                           s_mouseBindGrace, s_wasMouseAimDown,
                           "Aimbot External");

      static int s_lastBoundAimKey = 0;
      static ULONGLONG s_aimBindGrace = 0;
      static bool s_wasAimDown = false;
      handleMatchAimToggle(AimbotKey, AimbotActive, s_lastBoundAimKey,
                           s_aimBindGrace, s_wasAimDown, "Aimbot");

      static int s_lastBoundSilentKey = 0;
      static ULONGLONG s_silentBindGrace = 0;
      static bool s_wasSilentDown = false;
      handleMatchAimToggle(BrutalSilentKey, BrutalSilentEnable,
                           s_lastBoundSilentKey, s_silentBindGrace,
                           s_wasSilentDown, "Brutal Silent");

      static int s_lastBoundFlyKey = 0;
      static ULONGLONG s_flyBindGrace = 0;
      static bool s_wasFlyDown = false;
      handleMatchAimToggle(YorzenKey::FlyHackKey, Flywall, s_lastBoundFlyKey,
                           s_flyBindGrace, s_wasFlyDown, "Fly Hack");

      static int s_lastBoundComboTpKey = 0;
      static ULONGLONG s_comboTpGrace = 0;
      static bool s_wasComboTpDown = false;
      handleMatchAimToggle(ComboSilentTpKey, ComboSilentTpEnable,
                           s_lastBoundComboTpKey, s_comboTpGrace,
                           s_wasComboTpDown, "Silent + Teleport");

      static int s_lastBoundComboLagKey = 0;
      static ULONGLONG s_comboLagGrace = 0;
      static bool s_wasComboLagDown = false;
      handleMatchAimToggle(ComboSilentLagKey, ComboSilentLagEnable,
                           s_lastBoundComboLagKey, s_comboLagGrace,
                           s_wasComboLagDown, "Silent + WinDivert");
    }

    static bool hide = true;
    static int opticaly = 255;
    static int s_lastAlpha = -1;
    static int s_lastWinVis = -1;
    if ((hide && opticaly < 255) || (!hide && opticaly > 0)) {
      opticaly = static_cast<int>(ImLerp(
          static_cast<float>(opticaly), (opticaly <= 255 && hide) ? 300.f : 0.f,
          ImGui::GetIO().DeltaTime * 8.f));
      if (opticaly > 255)
        opticaly = 255;
      else if (opticaly < 0)
        opticaly = 0;
    }
    if (opticaly != s_lastAlpha) {
      SetLayeredWindowAttributes(hwnd, RGB(0, 0, 0),
                                 static_cast<BYTE>(opticaly), LWA_ALPHA);
      s_lastAlpha = opticaly;
    }
    const int curVis = (opticaly > 0) ? 1 : 0;
    if (curVis != s_lastWinVis) {
      ShowWindow(hwnd, curVis ? SW_SHOW : SW_HIDE);
      s_lastWinVis = curVis;
    }

    // =============================
    // 🔥 HIDE MENU
    // =============================
    if (GetAsyncKeyState(HideMenu) & 1) {
      if (Login_Verified)
        VyxnMain = !VyxnMain; // abre/cierra panel
      else
        VyxnLogin = !VyxnLogin; // abre/cierra login
      isClickable = (VyxnMain || VyxnLogin);
      ToggleClickability(isClickable);
    }

    if (GetAsyncKeyState(CloseMenu) & 1) {
      std::thread taskThread([]() {
        HWND hwnd;
        KillHDAdbProcesses();
        KillProcessByName("HD-LogCollector.exe");
        KillProcessByName("HD-GLCheck.exe");
        KillProcessByName("BstkSVC.exe");
        KillProcessByName("BlueStacksHelper.exe");
        KillProcessByName("conhost.exe");
        KillProcessByName("conhost.exe");
        KillProcessByName("conhost.exe");
        KillProcessByName("conhost.exe");
        KillProcessByName("conhost.exe");
        KillProcessByName("conhost.exe");
        KillProcessByName("conhost.exe");
        KillProcessByName("HD-Player.exe");

        ::DestroyWindow(hwnd);
        exit(0);
      });
      taskThread.detach();
    }

    // Fake Lag Rework
    if (GetAsyncKeyState(lag10) & 0x1) {
      FreezeHR2 = !FreezeHR2;

      if (beepsound) {
        Beep(FreezeHR2 ? 1500 : 800, 100);
      }

      if (FreezeHR2) {
        CreateThread(NULL, 0, FakeFreezeHR2, NULL, 0, NULL);
        MemoryLogs = "Fake Lag ReWork - Enabled!";
        notificationSystem.AddNotification(
            ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000,
            GetColorU32(c::element::notify::green_status));
      } else {
        MemoryLogs = "Fake Lag ReWork - Disabled!";
        notificationSystem.AddNotification(
            ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000,
            GetColorU32(c::element::notify::red_status));
      }
    }

    // FakeLag ReworkSlider
    if (GetAsyncKeyState(lag11) & 0x1) {
      std::thread([]() {
        FreezeHR2 = true;

        if (beepsound) {
          Beep(1500, 100);
        }

        CreateThread(NULL, 0, FakeFreezeHR2, NULL, 0, NULL);
        MemoryLogs = "Fake Lag ReWork Timer - Enabled!";
        notificationSystem.AddNotification(
            ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000,
            GetColorU32(c::element::notify::green_status));

        std::this_thread::sleep_for(
            std::chrono::milliseconds(static_cast<int>(lagrework * 1000)));

        FreezeHR2 = false;

        if (beepsound) {
          Beep(800, 100);
        }
        MemoryLogs = "Fake Lag ReWork Timer - Disabled!";
        notificationSystem.AddNotification(
            ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000,
            GetColorU32(c::element::notify::red_status));
      }).detach();
    }

    // Fake Lag v1.1
    if (GetAsyncKeyState(lag5) & 0x1) {
      FreezeHR = !FreezeHR;

      if (beepsound) {
        Beep(FreezeHR ? 1500 : 800, 100);
      }

      if (FreezeHR) {
        CreateThread(NULL, 0, FakeFreezeHR, NULL, 0, NULL);
        MemoryLogs = "Freeze Player - Enabled!";
        notificationSystem.AddNotification(
            ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000,
            GetColorU32(c::element::notify::green_status));
      } else {
        MemoryLogs = "Freeze Player - Disabled!";
        notificationSystem.AddNotification(
            ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000,
            GetColorU32(c::element::notify::red_status));
      }
    }

    // FakeLag v1.1 Slider
    if (GetAsyncKeyState(lag1) & 0x1) {
      std::thread([]() {
        FreezeHR = true;

        if (beepsound) {
          Beep(1500, 100);
        }

        CreateThread(NULL, 0, FakeFreezeHR, NULL, 0, NULL);
        MemoryLogs = "Freeze Player Timer - Enabled!";
        notificationSystem.AddNotification(
            ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000,
            GetColorU32(c::element::notify::green_status));

        std::this_thread::sleep_for(
            std::chrono::milliseconds(static_cast<int>(lag111 * 1000)));

        FreezeHR = false;

        if (beepsound) {
          Beep(800, 100);
        }
        MemoryLogs = "Freeze Player Timer - Disabled!";
        notificationSystem.AddNotification(
            ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000,
            GetColorU32(c::element::notify::red_status));
      }).detach();
    }

    // Fix Lag V2.1
    if (GetAsyncKeyState(lag8) & 0x1) {
      fakeLagV2Enabled = !fakeLagV2Enabled;
      var::fixlagv2 = fakeLagV2Enabled.load();

      if (beepsound) {
        Beep(fakeLagV2Enabled ? 1500 : 800, 100);
      }

      if (fakeLagV2Enabled) {
        handle = WinDivertOpen(filter, WINDIVERT_LAYER_NETWORK, 0, 0);
        if (handle == INVALID_HANDLE_VALUE) {
          MessageBoxA(NULL, "Error driver", NULL, NULL);
        } else {
          running = true;
          fixLagThread = std::thread(FixlagV2);
        }
        MemoryLogs = "Fake Lag V2.1 - Enabled!";
        notificationSystem.AddNotification(
            ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000,
            GetColorU32(c::element::notify::green_status));
      } else {
        running = false;
        if (fixLagThread.joinable())
          fixLagThread.join();
        if (handle != nullptr) {
          WinDivertClose(handle);
          handle = nullptr;
        }
        MemoryLogs = "Fake Lag V2.1 - Disabled!";
        notificationSystem.AddNotification(
            ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000,
            GetColorU32(c::element::notify::red_status));
      }
    }

    // Fake Lag Slider V2
    if (GetAsyncKeyState(lag6) & 0x1) {
      std::thread([]() {
        fakeLagV2Enabled = true;
        var::fixlagv2 = true;

        if (beepsound) {
          Beep(1500, 100);
        }

        handle = WinDivertOpen(filter, WINDIVERT_LAYER_NETWORK, 0, 0);
        if (handle == INVALID_HANDLE_VALUE) {
          MessageBoxA(NULL, "Error driver", NULL, NULL);
        } else {
          running = true;
          fixLagThread = std::thread(FixlagV2);
        }

        MemoryLogs = "Fake Lag V2 - Enabled!";
        notificationSystem.AddNotification(
            ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000,
            GetColorU32(c::element::notify::green_status));

        std::this_thread::sleep_for(
            std::chrono::milliseconds(static_cast<int>(lagTimeV2 * 1000)));

        running = false;
        fakeLagV2Enabled = false;
        var::fixlagv2 = false;

        if (fixLagThread.joinable())
          fixLagThread.join();
        if (handle != nullptr) {
          WinDivertClose(handle);
          handle = nullptr;
        }

        if (beepsound) {
          Beep(800, 100);
        }
        MemoryLogs = "Fake Lag V2 - Disabled!";
        notificationSystem.AddNotification(
            ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000,
            GetColorU32(c::element::notify::red_status));
      }).detach();
    }

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    {

      if (WaterMark) {
        ImGuiStyle *style = &ImGui::GetStyle();

        ImVec2 vp_pos = ImGui::GetMainViewport()->Pos;
        ImVec2 vp_size = ImGui::GetMainViewport()->Size;

        float paddingX = 15.f;
        ImVec2 pivot = ImVec2(1.f, 0.f);
        ImGui::SetNextWindowPos(
            ImVec2(vp_pos.x + vp_size.x - paddingX, vp_pos.y + 10),
            ImGuiCond_Always, pivot);
        ImGui::SetNextWindowSize(ImVec2(250, 55));

        ImGuiWindowFlags flags =
            ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar |
            ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoDecoration |
            ImGuiWindowFlags_NoFocusOnAppearing |
            ImGuiWindowFlags_NoBringToFrontOnFocus;

        ImGui::Begin("MakuCorpWatermark", nullptr, flags);
        {
          ImVec2 winPos = ImGui::GetWindowPos();
          ImVec2 winSize = ImGui::GetWindowSize();
          ImDrawList *bg = ImGui::GetBackgroundDrawList();

          ImU32 accentColor = GetColorU32(c::accent);

          bg->AddShadowRect(winPos, winPos + winSize, accentColor, 50.f,
                            ImVec2(0, 0));
          bg->AddRectFilled(winPos, winPos + winSize, IM_COL32(0, 0, 0, 255),
                            7.0f);
          bg->AddRect(winPos, winPos + winSize, accentColor, 7.0f, 0, 2.f);

          // --- TÍTULO CON ESPACIO PERSONALIZADO ---
          ImGui::PushFont(font::inter_bold);

          const char *text1 = "C O M M U N I T Y";
          const char *text2 = "M A K U C O R P";

          float width1 = ImGui::CalcTextSize(text1).x;
          float width2 = ImGui::CalcTextSize(text2).x;

          // --- AQUÍ CONTROLAS LA DISTANCIA ---
          float customSpacing = 4.0f; // Baja este número para pegarlos más
                                      // (incluso puedes usar 0)

          float totalTitleWidth = width1 + customSpacing + width2;
          float startX = (winSize.x - totalTitleWidth) * 0.5f;

          ImGui::SetCursorPos(ImVec2(startX, 10));
          ImGui::TextColored(ImVec4(1, 1, 1, 1), text1);

          // Forzamos el SameLine con el espacio exacto que calculamos
          ImGui::SameLine(0, customSpacing);
          ImGui::TextColored(ImVec4(c::accent), text2);
          ImGui::PopFont();

          // --- DESCRIPCIÓN ---
          ImGui::PushFont(font::inter_medium_widget);
          const char *descText = "Mejor Panel Del Momento";
          float descWidth = ImGui::CalcTextSize(descText).x;

          ImGui::SetCursorPos(ImVec2((winSize.x - descWidth) * 0.5f, 32));
          ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.8f, 1.0f), descText);
          ImGui::PopFont();
        }
        ImGui::End();
      }

      if (VyxnLogin) {

        ImVec2 screenCenter = ImGui::GetMainViewport()->GetCenter();
        ImGui::SetNextWindowPos(screenCenter, ImGuiCond_Once, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(340, 430));

        if (ImGui::Begin("MakuCorp", nullptr,
                         ImGuiWindowFlags_NoTitleBar |
                             ImGuiWindowFlags_NoResize |
                             ImGuiWindowFlags_NoBackground)) {
          ImVec2 winPos = ImGui::GetWindowPos();
          auto backgroud_list = ImGui::GetBackgroundDrawList();
          ImVec4 glowColor =
              ImVec4(c::accent.x, c::accent.y, c::accent.z, 0.6f);
          backgroud_list->AddShadowRect(winPos, winPos + ImVec2(340, 430),
                                        ImColor(glowColor), 40.f, ImVec2(0, 0),
                                        0, 7.0f);
          backgroud_list->AddShadowRect(winPos, winPos + ImVec2(340, 430),
                                        ImColor(c::accent), 15.f, ImVec2(0, 0),
                                        0, 7.0f);
          ImGui::GetBackgroundDrawList()->AddRect(
              winPos, winPos + ImVec2(340, 430), ImColor(c::accent), 7.0f, 0,
              2.0f);

          ImVec2 pos = ImGui::GetWindowPos();
          ImVec2 size = ImGui::GetWindowSize();
          ImDrawList *draw = ImGui::GetWindowDrawList();

          // --- FONDO PERSONALIZADO ---
          // Fondo negro/gris muy oscuro
          draw->AddRectFilled(pos, pos + size, IM_COL32(15, 15, 15, 255),
                              10.0f);
          // Borde de color (acento) para que se vea moderno
          draw->AddRect(pos, pos + size, ImColor(c::accent), 10.0f, 0, 2.0f);
          float window_width = ImGui::GetWindowSize().x;
          Worm();
          ImGui::PushFont(Nev);
          std::string title1 = "MAKU CORP";
          ImVec2 titlePos1 = ImVec2(45, 30);
          ImGui::ShadowText(title1.c_str(), ImColor(c::accent),
                            ImColor(c::accent), 30.f, titlePos1);
          ImGui::PopFont();

          ImGui::PushFont(Nev);
          std::string title2 = "P A N E L";
          ImVec2 titlePos2 = ImVec2(110, 65);
          ImGui::ShadowText(title2.c_str(), ImColor(255, 255, 255, 255),
                            ImColor(255, 255, 255, 255), 30.f, titlePos2);
          ImGui::PopFont();

          ImGui::SetCursorPos(ImVec2(20, 80));
          if (ImGui::BeginChild("##LoginFields", ImVec2(300, 300), false)) {
            ImGui::PushItemWidth(280);
            ImGui::TextDisabled("USER");
            ImGui::InputTextEx("a", "Username", var::Username,
                               IM_ARRAYSIZE(var::Username), ImVec2(280, 40),
                               NULL);

            ImGui::TextDisabled("PASS");
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 20.0f);
            ImGui::InputTextEx("b", "Password", var::Password,
                               IM_ARRAYSIZE(var::Password), ImVec2(280, 40),
                               NULL);

            ImGui::TextDisabled("Key");
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 20.0f);
            ImGui::InputTextEx("z", "Licence", var::Licence,
                               IM_ARRAYSIZE(var::Licence), ImVec2(280, 40),
                               NULL);

            if (ImGui::ButtonEx("Login", ImVec2(280, 40))) {
              std::thread taskThread([]() {
                KeyAuthApp.login(var::Username, var::Password);
                if (KeyAuthApp.response.success) {
                  if (remembertxt) {
                    SaveLicense(&var::Username[0]);
                    SaveLicense2(&var::Password[0]);
                  }
                  for (const auto &subs : KeyAuthApp.user_data.subscriptions) {
                    if (subs.name == "default") {
                      VyxnMain = true;
                      VyxnLogin = false;
                    }
                  }
                  notificationSystem.AddNotification(
                      ICON_WARNING, TituloVynx.c_str(),
                      "Your credentials are correct!", 2000,
                      GetColorU32(c::element::notify::green_status));
                } else {
                  notificationSystem.AddNotification(
                      ICON_WARNING, TituloVynx.c_str(), "Something Went Wrong!",
                      2000, GetColorU32(c::element::notify::red_status));
                }
              });
              taskThread.detach();
            }
            if (ImGui::ButtonEx("Register", ImVec2(280, 40))) {
              std::thread taskThread([]() {
                KeyAuthApp.regstr(var::Username, var::Password, var::Licence);
                if (KeyAuthApp.response.success) {
                  if (remembertxt) {
                    SaveLicense(&var::Username[0]);
                    SaveLicense2(&var::Password[0]);
                  }
                  for (const auto &subs : KeyAuthApp.user_data.subscriptions) {
                    if (subs.name == "default") {
                      VyxnMain = true;
                      VyxnLogin = false;
                    }
                  }
                  notificationSystem.AddNotification(
                      ICON_WARNING, TituloVynx.c_str(),
                      "Your credentials are correct!", 2000,
                      GetColorU32(c::element::notify::green_status));
                } else {
                  notificationSystem.AddNotification(
                      ICON_WARNING, TituloVynx.c_str(), "Something Went Wrong!",
                      2000, GetColorU32(c::element::notify::red_status));
                }
              });
              taskThread.detach();
            }
            ImGui::PopItemWidth();
            ImGui::EndChild();
            ImGui::SetCursorPos(ImVec2(20, 370));
            edited::KeybindVynx("Show | Hide Panel",
                                "Select your key to hide the Menu", &HideMenu);
          }
          ImGui::End();
        }
      }

      if (EnabledEsp || EspLineZ || EspBox || ESPHealth || ESPNameZ ||
          ESPBones || YorzenCheck::AimbotRage2 || Aimlock ||
          ScopeSniperEnable || YorzenCheck::NoRecoil || bSpinbotActive ||
          Flywall || YorzenKey::FlyHackKey != 0 ||
          YorzenEsp::Cheat::PullCheck || YorzenEsp::Cheat::TpBaseCheck ||
          SpeedHackEnable || CamLeftActive || CamFovEnable || AimbotKey != 0 ||
          AimbotStatus || AimbotActive || MouseAimEnable || MouseAimKey != 0 ||
          BrutalSilentEnable || BrutalSilentKey != 0 || TeleportV2Enable ||
          TeleportV2Key != 0 || ComboSilentTpEnable || ComboSilentTpKey != 0 ||
          ComboSilentLagEnable || ComboSilentLagKey != 0 || AttrWeapon2Plus ||
          SkylerInfinitEnable || BackJumpEnable || FreezeCamEnable ||
          QuickSwitchEnable || QuickSwitchAwmEnable ||
          YorzenCheck::NightMode || NightModeDumpEnable ||
          SniperScopeDumpEnable || NoRecoilV1Flags || NoRecoilV2Floats ||
          NoRecoilV4AntiKick || NoRecoilV5Curves) {
        ESPStart();
      }

      if (inicio2 == false) {
        if (remembertxt == true) {
          LoadLicense();
          LoadLicense2();
        }

        inicio2 = true;
      }

      // --- DENTRO DEL RENDER (watermarkxd) ---

      if (VyxnMain) {

        Login_Verified = true;
        ImVec2 screenCenter = ImGui::GetMainViewport()->GetCenter();
        ImGui::SetNextWindowPos(screenCenter, ImGuiCond_Once, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(c::bg::size);

        ImGuiStyle *style = &ImGui::GetStyle();

        style->WindowPadding = ImVec2(10, 10);
        style->ItemSpacing = ImVec2(20, 20);
        style->WindowBorderSize = 0;
        style->ScrollbarSize = 10.f;

        ImGui::Begin("MENU", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoResize |
                         ImGuiWindowFlags_NoFocusOnAppearing |
                         ImGuiWindowFlags_NoBringToFrontOnFocus);
        {

          if (part1)
            Trinage_background();
          if (part2)
            Heart();
          if (part3)
            Bear();
          if (part4)
            Worm();
          if (part5)
            BlackHole();

          ImGuiStyle *style = &ImGui::GetStyle();

          const ImVec2 &pos = GetWindowPos();
          const ImVec2 &region = GetContentRegionMax();
          const ImVec2 &spacing = style->ItemSpacing;

          ImGui::GetBackgroundDrawList()->AddRectFilledMultiColor(
              pos, pos + region, GetColorU32(c::bg::topbar, 1.f),
              GetColorU32(c::bg::topbar, 1.f), GetColorU32(c::black, 0.4f),
              GetColorU32(c::black, 0.4f), c::bg::rounding);

          ImGui::GetBackgroundDrawList()->AddRectFilled(
              pos + ImVec2(145, 60), pos + region,
              GetColorU32(c::bg::container), c::bg::rounding,
              ImDrawFlags_RoundCornersBottomRight);
          ImGui::GetBackgroundDrawList()->AddRectFilled(
              pos + ImVec2(145, 0), pos + ImVec2(region.x, 60),
              GetColorU32(c::bg::topbar), c::bg::rounding,
              ImDrawFlags_RoundCornersTopRight);
          ImGui::GetBackgroundDrawList()->AddLine(
              pos + ImVec2(0, 60), pos + ImVec2(region.x, 60),
              GetColorU32(c::bg::stroke), 1.f);

          // 1. Dibujamos el círculo
          ImVec2 circlePos = pos + ImVec2(region.x - (60 / 2), (60 / 2));
          float radius = 15.f;
          ImGui::GetBackgroundDrawList()->AddCircle(
              circlePos, radius, ImGui::GetColorU32(c::accent), 400.f, 2.f);

          ImVec2 p_min = ImVec2(circlePos.x - radius, circlePos.y - radius);
          ImVec2 p_max = ImVec2(circlePos.x + radius, circlePos.y + radius);
          ImGui::GetBackgroundDrawList()->AddImageRounded(
              (void *)texture::OddysseaLogo, p_min, p_max, ImVec2(0, 0),
              ImVec2(1, 1), ImGui::GetColorU32(IM_COL32_WHITE), 100.f);

          ImGui::GetBackgroundDrawList()->PushClipRect(
              pos + ImVec2(145, 60), pos + ImVec2(region), true);
          ImGui::GetBackgroundDrawList()->AddShadowCircle(
              pos + ImVec2(145, 160), 100, ImGui::GetColorU32(c::accent, 0.15f),
              400.f, ImVec2(0, 0), 0);
          ImGui::GetBackgroundDrawList()->AddShadowCircle(
              pos + ImVec2(region.x, 160), 100,
              ImGui::GetColorU32(c::accent, 0.15f), 400.f, ImVec2(0, 0), 0);
          ImGui::GetBackgroundDrawList()->AddShadowCircle(
              pos + ImVec2((145 + region.x) / 2, region.y), 100,
              ImGui::GetColorU32(c::accent, 0.15f), 400.f, ImVec2(0, 0), 0);
          ImGui::GetBackgroundDrawList()->PopClipRect();

          edited::RenderTextColor(
              font::inter_medium_big, pos, pos + ImVec2(145, 60),
              GetColorU32(c::element::text_active), "MAKU", ImVec2(0.5, 0.5));

          ImGui::SetCursorPos(ImVec2(10, 70));
          BeginGroup();
          {
            ID3D11ShaderResourceView *pageShortcuts[6] = {
                texture::ragebot, texture::legitbot, texture::visuals,
                texture::misc,    texture::world,    texture::settings};
            for (int i = 0; i < 6; i++)
              if (edited::Pages(i == var::page, var::pageNames[i],
                                pageShortcuts[i], var::buttonSize))
                var::page = i;
          }
          EndGroup();

          ImGui::SetCursorPos(ImVec2(region.x - (145 / 2), 60 - 35) / 2);

          edited::ICObutton(font::icomoon_default, "k", ImVec2(25, 35));

          if (edited::BeginPopupW("Languages",
                                  "Setting up languages in the menu.")) {

            edited::EndPopupW();
          }

          SameLine(0, 10);
          ImGui::InputTextEx("q", "Search", var::search,
                             IM_ARRAYSIZE(var::search), ImVec2(220, 35), NULL);
          SameLine(0, 10);
          edited::ICObutton(font::icomoon_default, "m", ImVec2(25, 35));

          if (edited::BeginPopupW("preview",
                                  "Setting up the 'ESP PREVIEW' function.")) {

            edited::EndPopupW();
          }

          var::tab_alpha = ImClamp(
              var::tab_alpha + (15.f * ImGui::GetIO().DeltaTime *
                                (var::page == var::active_tab ? 1.f : -1.f)),
              0.f, 1.f);
          if (var::tab_alpha == 0.f && var::tab_add == 0.f)
            var::active_tab = var::page;

          var::tab_right =
              ImLerp(var::tab_right,
                     var::page == var::active_tab ? 0.f : c::bg::size.x,
                     ImGui::GetIO().DeltaTime * 13.f);
          var::tab_left =
              ImLerp(var::tab_left, var::interactive ? c::bg::size.x : 0.f,
                     ImGui::GetIO().DeltaTime * 13.f);

          if (var::tab_alpha == 0.f)
            var::interactive = true;
          if (var::interactive && var::tab_left >= (c::bg::size.x - 0.6f))
            var::interactive = false;

          ImGui::SetCursorPos(
              !var::interactive
                  ? ImVec2(145.f + var::tab_right, 60.f)
                  : ImVec2(-c::bg::size.x + (145.f + var::tab_left), 60.f));

          PushClipRect(pos + ImVec2(145, 60),
                       pos + ImVec2(c::bg::size.x, c::bg::size.y), true);
          ImGui::BeginChild("CONTAINER", ImVec2(region.x - 145, region.y - 60));
          {

            if (var::active_tab == 0) {
              static bool isLoading = false;
              static float loadingProgress = 0.0f;
              static int loadingCountdown = 4;
              static bool showInfo = false;
              static std::string selectedVersion = "";
              static int targetVersion =
                  -1; // -1: Ninguno, 0: Normal, 1: Max, 2: x86
              static auto loadingStartTime = std::chrono::steady_clock::now();

              if (isLoading) {
                auto currentTime = std::chrono::steady_clock::now();
                auto elapsed =
                    std::chrono::duration_cast<std::chrono::milliseconds>(
                        currentTime - loadingStartTime)
                        .count();

                loadingProgress = elapsed / 4000.0f;
                loadingCountdown = 4 - (int)(elapsed / 1000);

                // --- CUANDO TERMINA LA ANIMACIÓN ---
                if (loadingProgress >= 1.0f) {
                  isLoading = false;
                  showInfo = true;
                  loadingProgress = 0.0f;

                  // Iniciamos la inyección real del ADB recién aquí
                  if (targetVersion != -1) {
                    initOffsets(targetVersion);
                    std::thread([]() {
                      hdPlayerWindow = INJECTESPADB();
                    }).detach();
                  }
                }

                // --- POSICIONAMIENTO DEL PANEL (Mantenido igual) ---
                ImVec2 child_size = ImVec2(500, 420);
                float posX = ((region.x - 145 - child_size.x) / 2) - 30.0f;
                float posY = ((region.y - child_size.y) / 2) - 60.0f;
                ImGui::SetCursorPos(ImVec2(posX, posY));

                ImGui::BeginChild("##LoadingScreen", child_size, false,
                                  ImGuiWindowFlags_NoScrollbar |
                                      ImGuiWindowFlags_NoBackground);
                {
                  ImDrawList *draw_list = ImGui::GetWindowDrawList();
                  ImVec2 pos = ImGui::GetCursorScreenPos();
                  ImVec2 center =
                      ImVec2(pos.x + child_size.x * 0.5f, pos.y + 110);
                  float time = (float)ImGui::GetTime();

                  // 1. Anillos Tech
                  draw_list->AddCircle(center, 75.0f,
                                       ImGui::GetColorU32(c::accent, 0.05f),
                                       100, 1.0f);
                  for (int i = 0; i < 8; i++) {
                    float angle = (time * 0.5f) + (i * (IM_PI * 2.0f / 8.0f));
                    draw_list->PathArcTo(center, 75.0f, angle, angle + 0.3f,
                                         20);
                    draw_list->PathStroke(ImGui::GetColorU32(c::accent, 0.4f),
                                          0, 2.0f);
                  }

                  // 2. Anillo de Progreso
                  draw_list->AddCircle(
                      center, 62.0f,
                      ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.1f), 100,
                      8.0f);
                  draw_list->PathArcTo(
                      center, 62.0f, -IM_PI / 2.0f,
                      (-IM_PI / 2.0f) + (IM_PI * 2.0f * loadingProgress), 100);
                  draw_list->PathStroke(ImGui::GetColorU32(c::accent), 0, 8.0f);

                  // 3. Anillo Giratorio
                  for (int i = 0; i < 3; i++) {
                    float rot = (time * 3.0f) + (i * (IM_PI * 2.0f / 3.0f));
                    draw_list->PathArcTo(center, 48.0f, rot, rot + 1.2f, 40);
                    draw_list->PathStroke(ImGui::GetColorU32(c::accent, 0.8f),
                                          0, 3.5f);
                  }

                  // 4. Porcentaje
                  char buf[32];
                  sprintf(buf, "%d%%", (int)(loadingProgress * 100));
                  ImGui::PushFont(font::inter_bold);
                  ImVec2 pSize = ImGui::CalcTextSize(buf);
                  draw_list->AddText(center -
                                         ImVec2(pSize.x * 0.5f, pSize.y * 0.5f),
                                     ImGui::GetColorU32(ImGuiCol_Text), buf);
                  ImGui::PopFont();

                  // Textos Informativos
                  ImGui::SetCursorPosY(215);
                  float vWidth = ImGui::CalcTextSize(selectedVersion.c_str()).x;
                  ImGui::SetCursorPosX((child_size.x - vWidth) * 0.5f);
                  ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f),
                                     selectedVersion.c_str());

                  ImGui::SetCursorPosY(240);
                  ImGui::PushFont(font::inter_bold);
                  char critBuf[128];
                  sprintf(critBuf, "CRITICAL INJECTION SEQUENCE: %ds",
                          loadingCountdown);
                  float critWidth = ImGui::CalcTextSize(critBuf).x;
                  ImGui::SetCursorPosX((child_size.x - critWidth) * 0.5f);
                  ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(
                                         ImGui::GetColorU32(c::accent)),
                                     critBuf);
                  ImGui::PopFont();

                  // Botón Abortar
                  ImGui::SetCursorPosY(325);
                  ImGui::SetCursorPosX((child_size.x - 280) * 0.5f);
                  if (ImGui::ButtonEx("ABORT INJECTION", ImVec2(280, 55))) {
                    isLoading = false;
                    targetVersion = -1;
                    notificationSystem.AddNotification(
                        ICON_WARNING, TituloVynx.c_str(), "Aborted!", 2000,
                        GetColorU32(c::element::notify::red_status));
                  }
                }
                ImGui::EndChild();
              } else if (showInfo) {
                // --- PANEL DE TRAMPAS (Se muestra después de inyectar) ---
                ImGui::BeginGroup();
                {
                  edited::BeginChild(
                      "Powers", ImVec2((region.x - (145 + spacing.x * 3)) / 2,
                                       120.0f)); // Ajusté el alto
                  {
                    if (edited::CheckboxNeon("Aimbot Rage Future",
                                             "High speed target lock",
                                             &YorzenCheck::AimbotRage2)) {
                      MemoryLogs = YorzenCheck::AimbotRage2
                                       ? "Aimbot Rage Activado!"
                                       : "Aimbot Rage Desactivado";
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          YorzenCheck::AimbotRage2
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }
                    if (edited::CheckboxWithPopup(
                            true, "Show Fov", "Draw FOV circle", &ShowFov,
                            &var::key[1], &var::m[1], &var::value[1], false,
                            true, var::col1,
                            picker_flags | ImGuiColorEditFlags_NoAlpha)) {
                    }
                    edited::SliderInt("Fov", &FovAll, 0, 1000, "%d px");
                  }
                  edited::EndChild();

                  edited::BeginChild(
                      "Complements",
                      ImVec2((region.x - (145 + spacing.x * 3)) / 2, 0));
                  {
                    if (edited::CheckboxNeon("Scope Sniper",
                                             "Sniper mode enhancement",
                                             &ScopeSniperEnable)) {
                      MemoryLogs = ScopeSniperEnable
                                       ? "Scope Sniper Activado!"
                                       : "Scope Sniper Desactivado";
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          ScopeSniperEnable
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }
                    if (edited::CheckboxNeon(
                            "Sniper Scope (Dump)",
                            "ShowCrosshair 0xAC4 + Bolt Cancel + Mira",
                            &SniperScopeDumpEnable)) {
                      if (!SniperScopeDumpEnable)
                        DumpFeatures::ApplySniperScopeDump(0, false, nullptr, 0,
                                                           0, 0, 0, false);
                      MemoryLogs = SniperScopeDumpEnable
                                       ? "Sniper Scope (Dump) Activado!"
                                       : "Sniper Scope (Dump) Desactivado";
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          SniperScopeDumpEnable
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }

                    if (edited::CheckboxNeon("Aim Lock", "Auto target lock",
                                             &Aimlock)) {
                      MemoryLogs = Aimlock ? "Aim Lock Activado!"
                                           : "Aim Lock Desactivado";
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          Aimlock
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }

                    if (edited::CheckboxNeon(
                            "NoRecoil V1: GunFeel Flags",
                            "Mas seguro: apaga flags enableRecoil/Shake/Spread",
                            &NoRecoilV1Flags)) {
                      MemoryLogs = NoRecoilV1Flags
                                       ? "NoRecoil V1 (GunFeel Flags) Activado!"
                                       : "NoRecoil V1 Desactivado";
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          NoRecoilV1Flags
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }
                    if (edited::CheckboxNeon(
                            "NoRecoil V2: GunFeel Floats",
                            "Escala hip/adsRecoil y Spread en ProfileData",
                            &NoRecoilV2Floats)) {
                      MemoryLogs =
                          NoRecoilV2Floats
                              ? "NoRecoil V2 (GunFeel Floats) Activado!"
                              : "NoRecoil V2 Desactivado";
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          NoRecoilV2Floats
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }
                    if (edited::CheckboxNeon("NoRecoil V3: WeaponData 0x80",
                                             "Clasico: floats WeaponData +0x80",
                                             &YorzenCheck::NoRecoil)) {
                      MemoryLogs = YorzenCheck::NoRecoil
                                       ? "NoRecoil V3 (WeaponData) Activado!"
                                       : "NoRecoil V3 Desactivado";
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          YorzenCheck::NoRecoil
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }
                    if (edited::CheckboxNeon(
                            "NoRecoil V4: Anti-Kick",
                            "Reset shotIndex + estabiliacion AimRotation",
                            &NoRecoilV4AntiKick)) {
                      MemoryLogs =
                          NoRecoilV4AntiKick
                              ? "NoRecoil V4 (Anti-Kick) Activado!"
                              : "NoRecoil V4 Desactivado";
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          NoRecoilV4AntiKick
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }
                    edited::SliderFloat("Recoil Porcentagem", &RecoilPercent,
                                        0.0f, 100.0f, "%.0f%%");
                    if (edited::CheckboxNeon(
                            "NoRecoil V5: GunFeel Curves",
                            "Escala ads/hip/return curves (Dump)",
                            &NoRecoilV5Curves)) {
                      if (!NoRecoilV5Curves)
                        DumpFeatures::ApplyNoRecoilV5Curves(0, false,
                                                            RecoilPercent);
                      MemoryLogs =
                          NoRecoilV5Curves
                              ? "NoRecoil V5 (GunFeel Curves) Activado!"
                              : "NoRecoil V5 Desactivado";
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          NoRecoilV5Curves
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }
                    if (edited::CheckboxNeon("Attributes Weapon 2+",
                                             "Damage, reload & clip boost",
                                             &AttrWeapon2Plus)) {
                      MemoryLogs = AttrWeapon2Plus
                                       ? "Attributes Weapon 2+ Activado!"
                                       : "Attributes Weapon 2+ Desactivado";
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          AttrWeapon2Plus
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }
                    if (edited::CheckboxNeon("Troca Rapido",
                                             "Fast weapon reload & switch boost",
                                             &QuickSwitchEnable)) {
                      MemoryLogs = QuickSwitchEnable
                                       ? "Troca Rapido Activado!"
                                       : "Troca Rapido Desactivado";
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          QuickSwitchEnable
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }
                    if (edited::CheckboxNeon(
                            "Troca Rapida AWM (Dump)",
                            "SwitchInterval 0 + AnimSpeed AWM + Bolt",
                            &QuickSwitchAwmEnable)) {
                      if (!QuickSwitchAwmEnable)
                        DumpFeatures::ApplyQuickSwitchAwmDump(0, false);
                      MemoryLogs = QuickSwitchAwmEnable
                                       ? "Troca Rapida AWM (Dump) Activado!"
                                       : "Troca Rapida AWM (Dump) Desactivado";
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          QuickSwitchAwmEnable
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }
                    if (edited::CheckboxNeon("Skyler Infinit",
                                             "Max client active skill CD reduction",
                                             &SkylerInfinitEnable)) {
                      MemoryLogs = SkylerInfinitEnable
                                       ? "Skyler Infinit Activado!"
                                       : "Skyler Infinit Desactivado";
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          SkylerInfinitEnable
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }
                    if (edited::CheckboxNeon("Modo Noite",
                                             "Dark night visual overlay",
                                             &YorzenCheck::NightMode)) {
                      MemoryLogs = YorzenCheck::NightMode
                                       ? "Modo Noite Activado!"
                                       : "Modo Noite Desactivado";
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          YorzenCheck::NightMode
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }
                    if (edited::CheckboxNeon(
                            "Modo Noite (Engine Dump)",
                            "BRNIGHT_ON + LevelVisualStyle + Weather",
                            &NightModeDumpEnable)) {
                      if (!NightModeDumpEnable)
                        DumpFeatures::ApplyNightModeDump(false);
                      MemoryLogs =
                          NightModeDumpEnable
                              ? "Modo Noite (Engine Dump) Activado!"
                              : "Modo Noite (Engine Dump) Desactivado";
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          NightModeDumpEnable
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }

                    if (edited::CheckboxNeon(
                            "Aimbot External",
                            "Solo lectura (SendInput por partida)",
                            &MouseAimEnable)) {
                      if (MouseAimEnable && !g_isInMatch) {
                        MouseAimEnable = false;
                        MemoryLogs =
                            "Aimbot External: entra a partida primero!";
                      } else {
                        MemoryLogs = MouseAimEnable
                                         ? "Aimbot External Acdtivado!"
                                         : "Aimbot External Desactivado";
                      }
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          MouseAimEnable
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }
                    edited::KeybindVynx("External Key",
                                        "Activar/desactivar en partida",
                                        &MouseAimKey);
                    edited::Combo("Target Bone", &ExtAimBone, ExtAimBones,
                                  IM_ARRAYSIZE(ExtAimBones));
                    edited::Combo("Trigger Mode", &ExtAimTrigger,
                                  ExtAimTriggers, IM_ARRAYSIZE(ExtAimTriggers));
                    edited::SliderFloat("External Smooth", &MouseAimSmooth,
                                        1.0f, 15.0f, "%.1f");
                    edited::CheckboxNeon("Visible Only",
                                         "Apuntar solo si es visible",
                                         &ExtAimVisCheck);
                    edited::CheckboxNeon("Ignore Knocked",
                                         "Ignorar enemigos derribados",
                                         &ExtAimIgnoreKnocked);
                  }
                  edited::EndChild();
                }
                ImGui::EndGroup();
                ImGui::SameLine();
                ImGui::BeginGroup();
                {
                  edited::BeginChild(
                      "Helper",
                      ImVec2((region.x - (145 + spacing.x * 3)) / 2, 145.0f));
                  {
                    edited::KeybindVynx("Pull Enemy", "Auto-lock",
                                        &YorzenKey::PullKey);
                    if (edited::CheckboxNeon("Spinbot",
                                             "Player rotation effect",
                                             &bSpinbotActive)) {
                      MemoryLogs = bSpinbotActive ? "Spinbot Activado!"
                                                  : "Spinbot Desactivado";
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          bSpinbotActive
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }
                    if (edited::CheckboxNeon("Fly Wall", "Pass through walls",
                                             &Flywall)) {
                      MemoryLogs = Flywall ? "Fly Wall Activado!"
                                           : "Fly Wall Desactivado";
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          Flywall
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }
                    if (edited::CheckboxNeon("Speed Hack",
                                             "Boost movement speed",
                                             &SpeedHackEnable)) {
                      MemoryLogs = SpeedHackEnable ? "Speed Hack Activado!"
                                                   : "Speed Hack Desactivado";
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          SpeedHackEnable
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }
                    edited::SliderFloat("Speed Scale", &SpeedHackScale, 1.0f,
                                        3.0f, "%.2fx");
                  }
                  edited::EndChild();

                  edited::BeginChild(
                      "Settings",
                      ImVec2((region.x - (145 + spacing.x * 3)) / 2, 0));
                  {
                    edited::SliderFloat("FOV IA", (float *)&FovIA, 1.0f, 100.0f,
                                        "%.0f px");
                    edited::SliderFloat("Distance Rage", (float *)&DisRage,
                                        1.0f, 100.0f, "%.0f m");
                    ImGui::Separator();
                    edited::KeybindVynx("Fly Hack Key", "Toggle Fly en partida",
                                        &YorzenKey::FlyHackKey);
                    edited::SliderFloat("Fly Height", &FlyHeightOffset, -3.0f,
                                        6.0f, "%.2f m");
                    if (edited::CheckboxNeon("Teleport Forward",
                                             "Dash hacia camara (V2 64-bit)",
                                             &TeleportV2Enable)) {
                      if (TeleportV2Enable && !g_isInMatch) {
                        TeleportV2Enable = false;
                        MemoryLogs = "Teleport Forward: entra a partida!";
                      } else {
                        MemoryLogs = TeleportV2Enable
                                         ? "Teleport Forward Activado!"
                                         : "Teleport Forward Desactivado";
                      }
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          TeleportV2Enable
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }
                    edited::KeybindVynx("Teleport Key", "Mantener para avanzar",
                                        &TeleportV2Key);
                    edited::SliderFloat("Teleport Speed", &TeleportV2Speed,
                                        0.5f, 15.0f, "%.1f");
                    ImGui::Separator();
                    if (edited::CheckboxNeon("BackJump",
                                             "Multi-jump & S+Space back leap",
                                             &BackJumpEnable)) {
                      if (BackJumpEnable && !g_isInMatch) {
                        BackJumpEnable = false;
                        MemoryLogs = "BackJump: entra a partida primero!";
                      } else {
                        MemoryLogs = BackJumpEnable ? "BackJump Activado!"
                                                    : "BackJump Desactivado";
                      }
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          BackJumpEnable
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }
                    if (edited::CheckboxNeon("Tela Parada",
                                             "Congelar camara (FollowCamera)",
                                             &FreezeCamEnable)) {
                      if (FreezeCamEnable && !g_isInMatch) {
                        FreezeCamEnable = false;
                        MemoryLogs = "Tela Parada: entra a partida primero!";
                      } else {
                        MemoryLogs = FreezeCamEnable
                                         ? "Tela Parada Activada!"
                                         : "Tela Parada Desactivada";
                      }
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                          2000,
                          FreezeCamEnable
                              ? GetColorU32(c::element::notify::green_status)
                              : GetColorU32(c::element::notify::red_status));
                    }
                  }
                  edited::EndChild();
                }
                ImGui::EndGroup();
              } else {
                // --- SELECCIÓN DE VERSIONES ---
                ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 30);
                float contentWidth = (150 * 3) + (40 * 2);
                float startX = (region.x - 145 - contentWidth) / 2;
                ImGui::SetCursorPosX(startX);

                // Función lambda pequeña para no repetir código de los 3
                // botones
                auto DrawVersionCard = [&](const char *name, void *texture,
                                           int versionID) {
                  ImGui::BeginGroup();
                  ImGui::PushFont(font::inter_bold);
                  float textWidth = ImGui::CalcTextSize(name).x;
                  ImGui::SetCursorPosX(ImGui::GetCursorPosX() +
                                       (150 - textWidth) / 2);
                  ImGui::Text(name);
                  ImGui::PopFont();
                  ImGui::Spacing();

                  ImVec2 imagePos = ImGui::GetCursorScreenPos();
                  ImGui::GetWindowDrawList()->AddImageRounded(
                      texture, imagePos,
                      ImVec2(imagePos.x + 150, imagePos.y + 150), ImVec2(0, 0),
                      ImVec2(1, 1), IM_COL32_WHITE, 15.0f);
                  ImGui::Dummy(ImVec2(150, 160));

                  if (ImGui::Button((std::string("Inject ") + name).c_str(),
                                    ImVec2(150, 45))) {
                    selectedVersion = name;
                    targetVersion =
                        versionID; // Guardamos cuál vamos a inyectar
                    isLoading = true;
                    loadingStartTime = std::chrono::steady_clock::now();
                    notificationSystem.AddNotification(
                        ICON_WARNING, TituloVynx.c_str(), "Preparing Engine...",
                        2000, GetColorU32(c::element::notify::green_status));
                  }
                  ImGui::EndGroup();
                };

                DrawVersionCard("Free Fire Normal", texture::FreeFireN, 0);
                ImGui::SameLine(0, 40);
                DrawVersionCard("Free Fire MAX", texture::FreeFireM, 1);
                ImGui::SameLine(0, 40);
                DrawVersionCard("Free Fire x86", texture::FreeFireX86, 2);
              }
            }

            if (var::active_tab == 1) {
              ImGui::BeginGroup();
              {
                edited::BeginChild(
                    "General",
                    ImVec2((region.x - (145 + spacing.x * 3)) / 2, 0));
                {
                  edited::Combo("Select Mode", &AimbotMode, AimbotSelected,
                                IM_ARRAYSIZE(AimbotSelected));
                  if (edited::CheckboxNeon("Aimbot - Status",
                                           "Last active time display",
                                           &AimbotStatus)) {
                  }
                  edited::BeginPopupW(
                      "Aimbot Status",
                      "Muestra la ultima vez que el jugador activo\nel "
                      "aimbot.\n\nImportante !\nAsegurate de tener el Panel "
                      "Status Activo.");
                  edited::KeybindVynx("Aimbot - Key",
                                      "Select a key for activation",
                                      &AimbotKey);
                  edited::BeginPopupW(
                      "Aimbot - Key",
                      "Aimbot Advanced : \nEsta funcion tiene un Auto Apuntado "
                      "y\nseguimiento al objetivo que le "
                      "asignes.\n\nActivacion : \nSe Activa en "
                      "partida\n\nCompatibilidad : \nInstancia Pie64 (ARM64)");
                  ImGui::Separator();
                  edited::CheckboxNeon("Bloquear Mira",
                                       "Mantener objetivo fijado mientras apuntas",
                                       &AimStickyLock);
                  edited::CheckboxNeon("Ignore Derrubados",
                                       "Ignorar enemigos derribados",
                                       &ExtAimIgnoreKnocked);
                  edited::CheckboxNeon("Aim Por Tiro",
                                       "Activar al disparar (LMB)",
                                       &AimOnFire);
                  edited::CheckboxNeon("Aim Por Mira",
                                       "Activar al apuntar (RMB / Mira)",
                                       &AimOnScope);
                  edited::CheckboxNeon("Show Aimbot FOV",
                                       "Mostrar circulo de FOV",
                                       &ShowFov);
                  edited::SliderInt("Aimbot FOV", &FovAll, 0, 600, "%d px");
                  edited::SliderFloat("Aimbot Smooth", &MouseAimSmooth, 1.0f,
                                      15.0f, "%.1f");
                  edited::Combo("Aimbot Target", &ExtAimBone, ExtAimBones,
                                IM_ARRAYSIZE(ExtAimBones));
                }
                edited::EndChild();

                edited::BeginChild(
                    "Complement",
                    ImVec2((region.x - (145 + spacing.x * 3)) / 2, 0));
                {
                  ImGui::TextColored(ImColor(GetColorU32(c::text::text_active)),
                                     "FakeLag Rework Settings");
                  edited::SliderFloat("Time (ms) Rework", &lagrework, 0.0f,
                                      4.5f, "%.1f");
                  edited::KeybindVynx("FakeLag Rework Key", "Rework shortcut",
                                      &lag11);
                  ImGui::Separator();
                  ImGui::TextColored(ImColor(GetColorU32(c::text::text_active)),
                                     "Brutal Silent (64-bit)");
                  if (edited::CheckboxNeon("Brutal Silent",
                                           "Bullet hit vector (por partida)",
                                           &BrutalSilentEnable)) {
                    if (BrutalSilentEnable && !g_isInMatch) {
                      BrutalSilentEnable = false;
                      MemoryLogs = "Brutal Silent: entra a partida primero!";
                    } else {
                      MemoryLogs = BrutalSilentEnable
                                       ? "Brutal Silent Activado!"
                                       : "Brutal Silent Desactivado";
                    }
                    notificationSystem.AddNotification(
                        ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                        2000,
                        BrutalSilentEnable
                            ? GetColorU32(c::element::notify::green_status)
                            : GetColorU32(c::element::notify::red_status));
                  }
                  edited::KeybindVynx("Silent Key",
                                      "Activar/desactivar en partida",
                                      &BrutalSilentKey);
                  edited::SliderInt("Headshot Rate", &BrutalSilentHeadRate, 0,
                                    100, "%d%%");
                  edited::CheckboxNeon("Velocity Lead",
                                       "Prediccion de movimiento",
                                       &BrutalSilentLead);
                  edited::CheckboxNeon("Silent Aggressive",
                                       "Escritura continua + ajuste cabeza",
                                       &BrutalSilentAggressive);
                }
                edited::EndChild();
              }
              ImGui::EndGroup();

              ImGui::SameLine();

              ImGui::BeginGroup();
              {
                YorzenEsp::FovX::ColorFov =
                    ImColor(var::col1[0], var::col1[1], var::col1[2], 1.0f);
                edited::BeginChild(
                    "General IA",
                    ImVec2((region.x - (145 + spacing.x * 3)) / 2, 0));
                {
                  edited::KeybindVynx("GhostLag - Key", "Ghost Mode",
                                      &YorzenKey::GhostLagKey);
                  edited::KeybindVynx("Tp to Base - Key", "Instant",
                                      &YorzenKey::TpBaseKey);
                  edited::SliderInt("Base - Distance", &TpDistance, 0, 200,
                                    "%d m");
                  ImGui::Separator();
                  ImGui::TextColored(ImColor(GetColorU32(c::text::text_active)),
                                     "Modulos Combinados (64-bit)");
                  if (edited::CheckboxNeon("Silent + Teleport",
                                           "Silent y avance/snap al disparar",
                                           &ComboSilentTpEnable)) {
                    if (ComboSilentTpEnable && !g_isInMatch) {
                      ComboSilentTpEnable = false;
                      MemoryLogs = "Silent + Teleport: entra a partida!";
                    } else {
                      MemoryLogs = ComboSilentTpEnable
                                       ? "Silent + Teleport Activado!"
                                       : "Silent + Teleport Desactivado";
                    }
                    notificationSystem.AddNotification(
                        ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                        2000,
                        ComboSilentTpEnable
                            ? GetColorU32(c::element::notify::green_status)
                            : GetColorU32(c::element::notify::red_status));
                  }
                  edited::KeybindVynx("Silent+TP Key", "Toggle en partida",
                                      &ComboSilentTpKey);
                  edited::Combo("Silent TP Mode", &ComboSilentTpMode,
                                ComboSilentTpModes,
                                IM_ARRAYSIZE(ComboSilentTpModes));

                  if (edited::CheckboxNeon("Silent + WinDivert",
                                           "Silent y red WinDivert al disparar",
                                           &ComboSilentLagEnable)) {
                    if (ComboSilentLagEnable && !g_isInMatch) {
                      ComboSilentLagEnable = false;
                      MemoryLogs = "Silent + WinDivert: entra a partida!";
                    } else {
                      MemoryLogs = ComboSilentLagEnable
                                       ? "Silent + WinDivert Activado!"
                                       : "Silent + WinDivert Desactivado";
                    }
                    notificationSystem.AddNotification(
                        ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(),
                        2000,
                        ComboSilentLagEnable
                            ? GetColorU32(c::element::notify::green_status)
                            : GetColorU32(c::element::notify::red_status));
                  }
                  edited::KeybindVynx("Silent+Lag Key", "Toggle en partida",
                                      &ComboSilentLagKey);
                  edited::Combo("WinDivert Module", &ComboLagMode,
                                ComboLagModes, IM_ARRAYSIZE(ComboLagModes));
                  edited::SliderFloat("Lag Max (s)", &ComboLagMaxSec, 0.5f,
                                      4.0f, "%.1f s");
                }
                edited::EndChild();

                edited::BeginChild(
                    "Helper",
                    ImVec2((region.x - (145 + spacing.x * 3)) / 2, 0));
                {
                  edited::KeybindVynx("Camera left",
                                      "Move your sights to the left",
                                      &Cameraleft);
                  edited::CheckboxNeon("Camera Custom",
                                       "Custom FOV & camera distance",
                                       &CamFovEnable);
                  edited::SliderFloat("Camera FOV", &CamFovOffset, -20.0f,
                                      45.0f, "%.0f");
                  edited::SliderFloat("Camera Distance", &CamBackOffset, -2.0f,
                                      5.0f, "%.2f m");
                }
                edited::EndChild();
              }
              ImGui::EndGroup();
            } else if (var::active_tab == 2) {
              ImGui::BeginGroup();
              {
                edited::BeginChild(
                    "Players",
                    ImVec2((region.x - (145 + spacing.x * 3)) / 2, 50.0f));

                {
                  // --- THE ELITE 7 CHAMS ---
                  edited::CheckboxNeon("Chams Glow", "Glow shell effect",
                                       &Glow);
                  edited::CheckboxNeon("Chams Animated", "Animated glow effect",
                                       &GlowAnimado);
                  edited::CheckboxNeon("Chams Galaxy", "Galaxy visual FX",
                                       &galaxy);
                  edited::CheckboxNeon("Chams Glitch", "Glitch visual FX",
                                       &Glitch);
                  edited::CheckboxNeon("Chams Matrix", "Matrix code style",
                                       &matrix);
                  edited::CheckboxNeon("Chams Volcano", "Lava visual style",
                                       &Lava);
                  edited::CheckboxNeon("Chams Legendary", "Legendary effect",
                                       &ChamsLegendario);
                }
                edited::EndChild();

                edited::BeginChild(
                    "Color settings",
                    ImVec2((region.x - (145 + spacing.x * 3)) / 2, 0));
                {
                  if (edited::ColorEdit4("Color Chams", (float *)&blendColor1,
                                         ImGuiColorEditFlags_NoSidePreview |
                                             ImGuiColorEditFlags_PickerHueBar |
                                             ImGuiColorEditFlags_NoOptions |
                                             ImGuiColorEditFlags_NoInputs)) {
                  }
                  if (edited::ColorEdit4("Color Wukong", (float *)&blendColor2,
                                         ImGuiColorEditFlags_NoSidePreview |
                                             ImGuiColorEditFlags_PickerHueBar |
                                             ImGuiColorEditFlags_NoOptions |
                                             ImGuiColorEditFlags_NoInputs)) {
                  }
                }
                edited::EndChild();
              }
              ImGui::EndGroup();

              ImGui::SameLine();

              ImGui::BeginGroup();
              {
                edited::BeginChild(
                    "Characters",
                    ImVec2((region.x - (145 + spacing.x * 3)) / 2, 0));
                {
                  edited::CheckboxNeon("Chams Wukong Solara 3D",
                                       "Solara 3D model", &WukongSolara);
                  edited::CheckboxNeon("Chams Raiden 3D", "Raiden 3D model",
                                       &Arana3D);
                  edited::CheckboxNeon("Chams Santino 3D", "Santino 3D model",
                                       &Santino3D);
                  edited::CheckboxNeon("Chams Orion 3D", "Orion 3D model",
                                       &Oreon);
                  edited::CheckboxNeon("Chams Wukong Color",
                                       "Wukong color mode", &ChamsWokung);
                  edited::CheckboxNeon("Mode RGB", "Rainbow color mode", &Rgb);
                }
                edited::EndChild();

                edited::BeginChild(
                    "Chams Configuration",
                    ImVec2((region.x - (145 + spacing.x * 3)) / 2, 0));
                {
                  edited::SliderInt("Distance Chams", &countThreshold, 0, 8000,
                                    "%d");
                  edited::SliderFloat("Width Glow", &lineWidth, 1.f, 10.f,
                                      "%.0f");
                  edited::SliderFloat("Frequency", &frequency, 1.f, 10.f,
                                      "%.1f");
                }
                edited::EndChild();
              }
              ImGui::EndGroup();
            } else if (var::active_tab == 3) {
              ImGui::BeginGroup();
              {
                edited::BeginChild(
                    "Esp Player",
                    ImVec2((region.x - (145 + spacing.x * 3)) / 2, 100.0f));
                {
                  edited::CheckboxNeon("Enabled Esp", "Master ESP switch",
                                       &EnabledEsp);
                  edited::CheckboxNeon("ESP Line", "Draw snaplines", &EspLineZ);
                  edited::CheckboxNeon("ESP Health", "Show health bar",
                                       &ESPHealth);
                  edited::CheckboxNeon("ESP Box", "Draw 2D boxes", &EspBox);
                  edited::CheckboxNeon("ESP Name", "Display names", &ESPNameZ);
                  edited::CheckboxNeon("ESP Bones", "Draw skeleton", &ESPBones);
                  edited::CheckboxNeon("ESP Weapon Icon", "Show weapon icon",
                                       &EspWeaponsICON);
                  edited::CheckboxNeon("ESP Weapon Text", "Show weapon name",
                                       &EspWeaponsTex);
                  edited::CheckboxNeon("360 Indicators", "Off-screen alerts",
                                       &EspRadar360);
                  edited::CheckboxNeon("ESP Radar", "Show minimap", &radar);
                }
                edited::EndChild();
              }
              ImGui::EndGroup();

              ImGui::SameLine();

              ImGui::BeginGroup();
              {
                edited::BeginChild(
                    "Esp Settings",
                    ImVec2((region.x - (145 + spacing.x * 3)) / 2, 0));
                {
                  edited::KeybindVynx("Clear Esp", "Reset cache",
                                      &YorzenKey::CacheKey);
                  edited::CheckboxNeon("RGB Mode", "Rainbow colors", &rgbMode);
                  edited::CheckboxNeon("Fuxck Wukong", "Reveal invisible",
                                       &ShowInvis);
                  edited::Combo("Line Type", &lineType, items2,
                                IM_ARRAYSIZE(items2), 4);
                  edited::Combo("Box Type", &BoxType, items3,
                                IM_ARRAYSIZE(items3), 4);
                  edited::Combo("Health Type", &VidaType, items4,
                                IM_ARRAYSIZE(items4), 4);
                  edited::SliderInt("Distace - Lines", &maxDistance, 0, 1000,
                                    "%d px");
                }
                edited::EndChild();
              }
              ImGui::EndGroup();
            } else if (var::active_tab == 4) {
              ImGui::BeginGroup();
              {
                edited::BeginChild(
                    "Freeze and Lag Always",
                    ImVec2((region.x - (145 + spacing.x * 3)) / 2, 0));
                {
                  edited::KeybindVynx("Fake Lag Rework", "Continuous rework",
                                      &lag10);
                  edited::KeybindVynx("Fake Lag V2.1", "Network desync", &lag8);
                  edited::KeybindVynx("Freeze Player", "Static freeze", &lag5);
                }
                edited::EndChild();
              }
              ImGui::EndGroup();

              ImGui::SameLine();

              ImGui::BeginGroup();
              {
                edited::BeginChild(
                    "Automatic Fake Lag",
                    ImVec2((region.x - (145 + spacing.x * 3)) / 2, 0));
                {
                  // --- Seccion Freeze Player ---
                  ImGui::TextColored(ImColor(GetColorU32(c::text::text_active)),
                                     "Freeze Player Settings");
                  edited::SliderFloat("Time (ms) Freeze", &lag111, 0.0f, 4.5f,
                                      "%.1f");
                  edited::KeybindVynx("Freeze Player Key", "Hold to freeze",
                                      &lag1);

                  // --- Seccion FakeLag v.2.1 ---
                  ImGui::TextColored(ImColor(GetColorU32(c::text::text_active)),
                                     "FakeLag v.2.1 Settings");
                  edited::SliderFloat("Time (ms) v2.1", &lagTimeV2, 0.0f, 4.5f,
                                      "%.1f");
                  edited::KeybindVynx("FakeLag V2 Key", "V2.1 shortcut", &lag6);
                }
                edited::EndChild();
              }
              ImGui::EndGroup();
            } else if (var::active_tab == 5) {
              ImGui::BeginGroup();
              {
                edited::BeginChild(
                    "Accuracy",
                    ImVec2((region.x - (145 + spacing.x * 3)) / 2, 0));
                {
                  edited::KeybindVynx("Hide Menu", "Toggle Visibility",
                                      &HideMenu);
                  edited::KeybindVynx("Close Menu", "End Process", &CloseMenu);
                }
                edited::EndChild();

                edited::BeginChild(
                    "Social networks",
                    ImVec2((region.x - (145 + spacing.x * 3)) / 2, 0));
                {
                  if (ImGui::ButtonEx("Youtube | MakuCorp", ImVec2(250, 40),
                                      0)) {
                    ShellExecuteA(
                        NULL, "open",
                        "https://youtu.be/5SyjODFrkAg?si=dr8533ZhKJGhfZOZ",
                        NULL, NULL, SW_SHOWNORMAL);
                    ShellExecuteA(
                        NULL, "open",
                        "https://youtu.be/sDsCmuBiKrc?si=YBp0ct6lI2nworVD",
                        NULL, NULL, SW_SHOWNORMAL);
                  }

                  if (ImGui::ButtonEx("Tiktok | MakuCorp", ImVec2(250, 40),
                                      0)) {
                    ShellExecuteA(NULL, "open",
                                  "https://www.tiktok.com/@mxtewz?lang=es",
                                  NULL, NULL, SW_SHOWNORMAL);
                  }

                  if (ImGui::ButtonEx("Discord | MakuCorp", ImVec2(250, 40),
                                      0)) {
                    ShellExecuteA(NULL, "open", "https://discord.gg/WtygJQraEX",
                                  NULL, NULL, SW_SHOWNORMAL);
                  }
                }
                edited::EndChild();
              }
              ImGui::EndGroup();

              ImGui::SameLine();

              ImGui::BeginGroup();
              {
                edited::BeginChild(
                    "Menu Design",
                    ImVec2((region.x - (145 + spacing.x * 3)) / 2, 0));
                {
                  if (edited::ColorEdit4("Main Color", &c::accent.x,
                                         picker_flags)) {
                  }
                  static bool streammode = false;
                  if (edited::CheckboxNeon("Stream Mode", "Hide from capture",
                                           &streammode)) {
                    if (streammode) {
                      SetWindowDisplayAffinity(GetActiveWindow(),
                                               WDA_EXCLUDEFROMCAPTURE);
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(),
                          "Modo Streamer - Enabled!", 2000,
                          GetColorU32(c::element::notify::green_status));
                    } else {
                      SetWindowDisplayAffinity(GetActiveWindow(), WDA_NONE);
                      notificationSystem.AddNotification(
                          ICON_WARNING, TituloVynx.c_str(),
                          "Modo Streamer - Disabled!", 2000,
                          GetColorU32(c::element::notify::red_status));
                    }
                  }

                  edited::CheckboxNeon("WaterMark", "Show branding",
                                       &WaterMark);

                  const char *items[6]{"None", "Triangle", "Heart",
                                       "Draw", "Worm",     "BlackHole"};
                  static int select = 4;
                  edited::Combo("Select Particle", &select, items,
                                IM_ARRAYSIZE(items));

                  part1 = (select == 1);
                  part2 = (select == 2);
                  part3 = (select == 3);
                  part4 = (select == 4);
                  part5 = (select == 5);
                }
                edited::EndChild();
              }
              ImGui::EndGroup();
            }

            ImGui::EndChild();
          }
          PopClipRect();
        }
        ImGui::End();
      }
      notificationSystem.DrawNotifications();
      GhxstlyRpc();
    }
    ImGui::Render();
    const float clear_color_with_alpha[4] = {0.f, 0.f, 0.f, 0.f};
    g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView,
                                            nullptr);
    g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView,
                                               clear_color_with_alpha);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    g_pSwapChain->Present(1, 0); // Present with vsync
  }

  ImGui_ImplDX11_Shutdown();
  ImGui_ImplWin32_Shutdown();
  ImGui::DestroyContext();

  CleanupDeviceD3D();
  ::DestroyWindow(hwnd);
  ::UnregisterClassA(wc.lpszClassName, wc.hInstance);

  return;
}

#ifdef _WINDLL

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpReserved) {
  if (fdwReason == DLL_PROCESS_ATTACH) {
    DisableThreadLibraryCalls(hinstDLL);
    hCurrentModule = hinstDLL;
    hCurrentUIThread =
        CreateThread(nullptr, NULL, (LPTHREAD_START_ROUTINE)VynxMain, nullptr,
                     NULL, nullptr);
    // Nuevo hilo agregado
    CreateThread(nullptr, NULL, (LPTHREAD_START_ROUTINE)Start, hinstDLL, NULL,
                 nullptr);
  }

  if (fdwReason == DLL_PROCESS_DETACH)
    TerminateThread(hCurrentUIThread, 0);

  return TRUE;
}

#else

int APIENTRY WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
  VynxMain();
  return 0;
}

#endif

bool CreateDeviceD3D(HWND hWnd) {
  DXGI_SWAP_CHAIN_DESC sd;
  ZeroMemory(&sd, sizeof(sd));
  sd.BufferCount = 2;
  sd.BufferDesc.Width = 0;
  sd.BufferDesc.Height = 0;
  sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
  sd.BufferDesc.RefreshRate.Numerator = 60;
  sd.BufferDesc.RefreshRate.Denominator = 1;
  sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
  sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
  sd.OutputWindow = hWnd;
  sd.SampleDesc.Count = 1;
  sd.SampleDesc.Quality = 0;
  sd.Windowed = TRUE;
  sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

  UINT createDeviceFlags = 0;

  D3D_FEATURE_LEVEL featureLevel;
  const D3D_FEATURE_LEVEL featureLevelArray[2] = {
      D3D_FEATURE_LEVEL_11_0,
      D3D_FEATURE_LEVEL_10_0,
  };
  HRESULT res = D3D11CreateDeviceAndSwapChain(
      nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags,
      featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain,
      &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
  if (res == DXGI_ERROR_UNSUPPORTED)
    res = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_WARP, nullptr, createDeviceFlags,
        featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain,
        &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
  if (res != S_OK)
    return false;

  CreateRenderTarget();
  return true;
}

void CleanupDeviceD3D() {
  CleanupRenderTarget();
  if (g_pSwapChain) {
    g_pSwapChain->Release();
    g_pSwapChain = nullptr;
  }
  if (g_pd3dDeviceContext) {
    g_pd3dDeviceContext->Release();
    g_pd3dDeviceContext = nullptr;
  }
  if (g_pd3dDevice) {
    g_pd3dDevice->Release();
    g_pd3dDevice = nullptr;
  }
}

void CreateRenderTarget() {
  ID3D11Texture2D *pBackBuffer;
  g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
  g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr,
                                       &g_mainRenderTargetView);
  pBackBuffer->Release();
}

void CleanupRenderTarget() {
  if (g_mainRenderTargetView) {
    g_mainRenderTargetView->Release();
    g_mainRenderTargetView = nullptr;
  }
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd,
                                                             UINT msg,
                                                             WPARAM wParam,
                                                             LPARAM lParam);

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
  if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
    return true;

  switch (msg) {
  case WM_SIZE:
    if (wParam == SIZE_MINIMIZED)
      return 0;
    g_ResizeWidth = (UINT)LOWORD(lParam);
    g_ResizeHeight = (UINT)HIWORD(lParam);
    return 0;
  case WM_SYSCOMMAND:
    if ((wParam & 0xfff0) == SC_KEYMENU)
      return 0;
    break;
  case WM_DESTROY:
    ::PostQuitMessage(0);
    return 0;
  }
  return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}
