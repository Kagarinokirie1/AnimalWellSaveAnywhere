#include "ModMain.h"
#include "Version.h"
#include "Log.h"
#include "Config.h"
#include "GameAddresses.h"
#include "HotkeyPoller.h"

DWORD WINAPI ModThreadProc(LPVOID) {
    Sleep(2000);  // 等游戏加载完（DllMain 阶段不要做这些事）
    LogInit();
    LoadConfig();
    LogLine("========== %s v%s 已加载 ==========", AWSA_MOD_NAME_ANSI, AWSA_MOD_VERSION_ANSI);
    LogLine("[启动] pid=%lu module=%p", (unsigned long)GetCurrentProcessId(), (void*)GetModuleHandleW(nullptr));

    if (!ResolveGameAddresses()) {
        LogLine("[启动] 地址解析失败，Mod 不启用");
        return 0;
    }
    RunHotkeyLoop();
    return 0;
}
