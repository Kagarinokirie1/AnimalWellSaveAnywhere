#include <windows.h>

typedef DWORD (WINAPI *PFN_XInputGetState)(DWORD dwUserIndex, void* pState);
typedef DWORD (WINAPI *PFN_XInputSetState)(DWORD dwUserIndex, void* pVibration);

static HMODULE g_sysModule = nullptr;
static PFN_XInputGetState g_realGetState = nullptr;
static PFN_XInputSetState g_realSetState = nullptr;

static void EnsureSystemXInput() {
    if (g_realGetState && g_realSetState) return;
    wchar_t path[MAX_PATH * 2] = {0};
    UINT n = GetSystemDirectoryW(path, (UINT)(sizeof(path) / sizeof(path[0])));
    if (n == 0 || n >= MAX_PATH) return;
    wcscat(path, L"\\XInput9_1_0.dll");
    HMODULE h = LoadLibraryW(path);
    if (!h) return;
    g_sysModule = h;
    g_realGetState = (PFN_XInputGetState)GetProcAddress(h, "XInputGetState");
    g_realSetState = (PFN_XInputSetState)GetProcAddress(h, "XInputSetState");
}

// 导出：与系统 XInput9_1_0.dll 的同名函数签名一致，转发给 System32 的真身。
extern "C" __declspec(dllexport) DWORD WINAPI XInputGetState(DWORD dwUserIndex, void* pState) {
    EnsureSystemXInput();
    if (!g_realGetState) return 1167;  // ERROR_DEVICE_NOT_CONNECTED
    return g_realGetState(dwUserIndex, pState);
}

extern "C" __declspec(dllexport) DWORD WINAPI XInputSetState(DWORD dwUserIndex, void* pVibration) {
    EnsureSystemXInput();
    if (!g_realSetState) return 1167;
    return g_realSetState(dwUserIndex, pVibration);
}
