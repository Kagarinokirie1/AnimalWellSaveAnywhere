#include "ExactPositionRestorer.h"
#include "GameAddresses.h"
#include "SavedPoint.h"
#include "Log.h"

#include <windows.h>
#include <cmath>

static int   g_lastGameState = -1;
static bool  g_pendingRestore = false;
static DWORD g_enterGameTick = 0;

// 读档时的「恢复精确位置」：把 player_position(app+0x93670) 写成记录值。
// 直接用 WriteProcessMemory 之外，还必须把 player_state(player+0x5D)=18 并持续写入，
// 这是同版本 MAXWELL 的「鼠标传送」用的同一招（见 docs/存档系统分析.md §7）。
static void TryRestore(uintptr_t app) {
    SavedPoint rec;
    if (!LoadSavedPoint(&rec)) return;

    uint8_t slot = *(uint8_t*)(app + AppOffsets::CurrentSlot);
    int32_t roomX = *(int32_t*)(app + AppOffsets::Player + AppOffsets::PlayerRoom);
    int32_t roomY = *(int32_t*)(app + AppOffsets::Player + AppOffsets::PlayerRoom + 4);
    if (rec.slot != (int32_t)slot || rec.roomX != roomX || rec.roomY != roomY) {
        LogLine("[精确] 有位置记录但槽位/房间不匹配（记录 slot=%d room=%d,%d / 当前 slot=%u room=%d,%d），不恢复",
                rec.slot, rec.roomX, rec.roomY, (unsigned)slot, roomX, roomY);
        return;
    }

    uintptr_t player = app + AppOffsets::Player;
    float* px = (float*)(player);
    if (fabs(*px - rec.x) < 0.01f && fabs(*(px + 1) - rec.y) < 0.01f) {
        LogLine("[精确] 已在保存时坐标 (%.2f, %.2f)，无需恢复", rec.x, rec.y);
        return;
    }

    LogLine("[精确] 读档后玩家在 (%.2f, %.2f)，恢复到保存时坐标 (%.2f, %.2f)",
            *px, *(px + 1), rec.x, rec.y);

    DWORD start = GetTickCount();
    while (GetTickCount() - start < 600) {
        *(float*)(player) = rec.x;
        *(float*)(player + 4) = rec.y;
        *(float*)(player + 8) = 0.0f;
        *(float*)(player + 12) = 0.0f;
        *(uint8_t*)(player + AppOffsets::PlayerState) = 18;
        Sleep(1);
    }
    start = GetTickCount();
    while (GetTickCount() - start < 250) {
        *(uint8_t*)(player + AppOffsets::PlayerState) = 0;
        Sleep(1);
    }

    LogLine("[精确] 恢复完成，当前坐标 (%.2f, %.2f) 状态=%d",
            *(float*)(player), *(float*)(player + 4),
            (int)*(uint8_t*)(player + AppOffsets::PlayerState));
}

void CaptureSavedPointForSave(uintptr_t app) {
    uintptr_t player = app + AppOffsets::Player;
    SavedPoint rec;
    rec.slot  = (int32_t)*(uint8_t*)(app + AppOffsets::CurrentSlot);
    rec.roomX = *(int32_t*)(app + AppOffsets::Player + AppOffsets::PlayerRoom);
    rec.roomY = *(int32_t*)(app + AppOffsets::Player + AppOffsets::PlayerRoom + 4);
    rec.x = *(float*)(player);
    rec.y = *(float*)(player + 4);
    SaveSavedPoint(rec);
    LogLine("[精确] 已记录保存时坐标 (%.2f, %.2f) slot=%d room=(%d,%d)",
            rec.x, rec.y, rec.slot, rec.roomX, rec.roomY);
}

void PollExactPositionRestore(uintptr_t app) {
    int gs = *(int*)(app + AppOffsets::GameState);
    DWORD now = GetTickCount();

    if (gs == 4 && g_lastGameState != 4) {
        // 刚进入游戏：此时还在读档的落地动画里（pos 可能是 (7,0.13)），不能马上写。
        g_pendingRestore = true;
        g_enterGameTick = now;
    }
    if (gs == 4 && g_pendingRestore && (DWORD)(now - g_enterGameTick) >= 1200) {
        g_pendingRestore = false;
        TryRestore(app);
    }
    if (gs != 4) g_pendingRestore = false;  // 回菜单/其它界面后，下一次进游戏可再次尝试
    g_lastGameState = gs;
}

void ResetExactPositionRestorer() {
    g_lastGameState = -1;
    g_pendingRestore = false;
    g_enterGameTick = 0;
}
