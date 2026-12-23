#include "HotkeyPoller.h"
#include "Config.h"
#include "SaveService.h"
#include "GameAddresses.h"
#include "ExactPositionRestorer.h"
#include "Log.h"

#include <windows.h>

static bool IsGameForeground() {
    HWND fg = GetForegroundWindow();
    if (!fg) return false;
    DWORD pid = 0;
    GetWindowThreadProcessId(fg, &pid);
    return pid == GetCurrentProcessId();
}

void RunHotkeyLoop() {
    LogLine("[热键] 轮询开始：VK=0x%02X 前台限制=%d 冷却=%dms",
            g_config.hotkeyVk, (int)g_config.requireForeground, g_config.cooldownMs);
    bool wasDown = false;
    DWORD lastTick = 0;
    for (;;) {
        Sleep(15);
        // 每圈都检查是否进入了游戏（读档完成）→ 按记录恢复精确坐标。
        if (g_addrs.slotsGlobal) {
            uintptr_t app = *(uintptr_t*)g_addrs.slotsGlobal;
            if (app) PollExactPositionRestore(app);
        }
        if (!g_config.enabled || g_config.hotkeyVk == 0) { wasDown = false; continue; }
        SHORT st = GetAsyncKeyState(g_config.hotkeyVk);
        bool down = (st & 0x8000) != 0;
        if (down && !wasDown) {
            DWORD now = GetTickCount();
            bool fgOk = !g_config.requireForeground || IsGameForeground();
            if (fgOk && (DWORD)(now - lastTick) >= (DWORD)g_config.cooldownMs) {
                lastTick = now;
                SaveNow();
            }
        }
        wasDown = down;
    }
}
