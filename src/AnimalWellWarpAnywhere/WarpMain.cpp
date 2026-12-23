#include "WarpMain.h"
#include "WarpAddresses.h"
#include "WarpMapClick.h"
#include "WarpLog.h"
#include <windows.h>

DWORD WINAPI WarpThreadProc(LPVOID) {
    Sleep(2000);
    WarpLogInit();
    WarpLog("========== AnimalWellWarpAnywhere v0.2.0 已加载 ==========");
    if (!ResolveWarpAddresses()) { WarpLog("[启动] 地址解析失败，不启用"); return 0; }
    for (;;) { Sleep(10); WarpMapClickPoll(); }
}
