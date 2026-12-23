#include <windows.h>
#include "ModMain.h"

// 本 DLL 以 xinput9_1_0.dll 之名放在游戏根目录，被 Animal Well 的静态导入加载。
// DllMain 只负责起后台线程，别的都在 ModThreadProc 里做（不要在 loader lock 里做重活）。
BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    (void)lpReserved;
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        HANDLE h = CreateThread(nullptr, 0, ModThreadProc, nullptr, 0, nullptr);
        if (h) CloseHandle(h);
    }
    return TRUE;
}
