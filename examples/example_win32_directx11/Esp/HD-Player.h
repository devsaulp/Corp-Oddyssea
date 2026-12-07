#pragma once
// Renderizado
HWND RenderWindow = nullptr;

inline std::vector<DWORD> GetProcessIdsByName(const std::wstring& ProcessName)
{
    std::vector<DWORD> processIds;

    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE)
        return processIds;

    PROCESSENTRY32W processEntry;
    processEntry.dwSize = sizeof(PROCESSENTRY32W);

    if (Process32FirstW(hSnapshot, &processEntry))
    {
        do
        {
            std::wstring exeFileName = processEntry.szExeFile;
            if (_wcsicmp(ProcessName.c_str(), exeFileName.c_str()) == 0)
            {
                processIds.push_back(processEntry.th32ProcessID);
            }
        } while (Process32NextW(hSnapshot, &processEntry));
    }

    CloseHandle(hSnapshot);
    return processIds;
}

struct RenderWindowSearch {
    DWORD pid = 0;
    HWND exactMatch = nullptr;
    HWND fallbackMatch = nullptr;
    LONG fallbackArea = 0;
};

inline BOOL CALLBACK EnumChildWindowsProc(HWND hWnd, LPARAM lParam)
{
    RenderWindowSearch* search = reinterpret_cast<RenderWindowSearch*>(lParam);
    if (!search)
        return FALSE;

    char windowName[256] = {};
    GetWindowTextA(hWnd, windowName, sizeof(windowName));
    std::string name(windowName);

    char className[256] = {};
    GetClassNameA(hWnd, className, sizeof(className));
    std::string class_str(className);

    if ((name == "_ctl.Window" && class_str.find("BlueStacksApp") != std::string::npos) ||
        (name == "HD-Player" && class_str.find("Qt") != std::string::npos))
    {
        search->exactMatch = hWnd;
        RenderWindow = hWnd;
        return FALSE;
    }

    if (IsWindowVisible(hWnd))
    {
        RECT rc{};
        if (GetClientRect(hWnd, &rc))
        {
            LONG w = rc.right - rc.left;
            LONG h = rc.bottom - rc.top;
            LONG area = w * h;
            if (w >= 200 && h >= 200 && area > search->fallbackArea)
            {
                search->fallbackArea = area;
                search->fallbackMatch = hWnd;
            }
        }
    }

    return TRUE;
}

inline BOOL CALLBACK EnumWindowsProc(HWND hWnd, LPARAM lParam)
{
    RenderWindowSearch* search = reinterpret_cast<RenderWindowSearch*>(lParam);
    if (!search)
        return FALSE;

    DWORD windowProcessId = 0;
    GetWindowThreadProcessId(hWnd, &windowProcessId);

    if (windowProcessId == search->pid && IsWindowVisible(hWnd))
    {
        EnumChildWindows(hWnd, EnumChildWindowsProc, lParam);
        if (search->exactMatch != nullptr)
            return FALSE;

        RECT rc{};
        if (GetClientRect(hWnd, &rc))
        {
            LONG w = rc.right - rc.left;
            LONG h = rc.bottom - rc.top;
            LONG area = w * h;
            if (w >= 200 && h >= 200 && area > search->fallbackArea)
            {
                search->fallbackArea = area;
                search->fallbackMatch = hWnd;
            }
        }
    }

    return TRUE;
}

inline HWND FindRenderWindow()
{
    RenderWindow = nullptr;
    RenderWindowSearch search{};

    DWORD selfPid = GetCurrentProcessId();
    search.pid = selfPid;
    EnumWindows(EnumWindowsProc, reinterpret_cast<LPARAM>(&search));
    if (search.exactMatch)
    {
        RenderWindow = search.exactMatch;
        return RenderWindow;
    }

    auto blueStacksProcesses = GetProcessIdsByName(L"HD-Player.exe");
    for (DWORD processId : blueStacksProcesses)
    {
        if (processId == selfPid)
            continue;
        search.pid = processId;
        EnumWindows(EnumWindowsProc, reinterpret_cast<LPARAM>(&search));
        if (search.exactMatch)
        {
            RenderWindow = search.exactMatch;
            return RenderWindow;
        }
    }

    if (search.fallbackMatch)
    {
        RenderWindow = search.fallbackMatch;
    }

    return RenderWindow;
}
