#pragma once

#include <windows.h>

// 后台线程入口：等游戏就绪 → 解析地址 → 读配置 → 热键轮询。
DWORD WINAPI ModThreadProc(LPVOID param);
