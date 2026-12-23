#pragma once

#include <cstdint>

// 随时存档时额外记录的「精确位置」（原版存档只存房间坐标 SavedRoomPos，不存像素坐标）。
// 存在 <游戏目录>\AnimalWellSaveAnywhere.pos，二进制格式。
struct SavedPoint {
    int32_t slot;
    int32_t roomX;
    int32_t roomY;
    float   x;
    float   y;
};

bool SaveSavedPoint(const SavedPoint& point);
bool LoadSavedPoint(SavedPoint* out);
bool ClearSavedPoint();
