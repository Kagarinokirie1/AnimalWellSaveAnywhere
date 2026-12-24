#include "WarpMain.h"
#include "WarpAddresses.h"
#include "WarpMapClick.h"
#include "WarpCursor.h"
#include "WarpLog.h"
#include <windows.h>

DWORD WINAPI WarpThreadProc(LPVOID) {
    Sleep(2000);
    WarpLogInit();
    WarpLog("========== AnimalWellWarpAnywhere v0.1.1 已加载 ==========");
    if (!ResolveWarpAddresses()) { WarpLog("[启动] 地址解析失败，不启用"); return 0; }
    CreateThread(nullptr, 0, WarpCursorThread, nullptr, 0, nullptr);
    for (;;) { Sleep(10); WarpMapClickPoll(); WarpCursorUpdate(); }
}
