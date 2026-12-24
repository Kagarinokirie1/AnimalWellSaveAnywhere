#pragma once
#include <windows.h>
// 原版地图屏（player_state==8）时游戏不显示鼠标指针 → 自绘一个屏幕置顶的十字准星叠层。
DWORD WINAPI WarpCursorThread(LPVOID);
void WarpCursorUpdate();
