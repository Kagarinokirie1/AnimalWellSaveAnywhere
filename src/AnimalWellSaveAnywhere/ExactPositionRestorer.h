#pragma once

#include <cstdint>

// 随时存档时：记下玩家当前的精确坐标（float x,y），写入 AnimalWellSaveAnywhere.pos。
void CaptureSavedPointForSave(uintptr_t app);

// 每帧轮询时调用：检测「进入游戏（game_state 1/2/3/5 -> 4）」的瞬间，若房间/槽位匹配，
// 就把玩家精确位置恢复到上次随时存档时的坐标。
void PollExactPositionRestore(uintptr_t app);

// 重新开始一轮（测试/状态重置用）。
void ResetExactPositionRestorer();
