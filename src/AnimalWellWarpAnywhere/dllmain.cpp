#include <windows.h>
#include "WarpMain.h"

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    (void)lpReserved;
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        HANDLE h = CreateThread(nullptr, 0, WarpThreadProc, nullptr, 0, nullptr);
        if (h) CloseHandle(h);
    }
    return TRUE;
}
