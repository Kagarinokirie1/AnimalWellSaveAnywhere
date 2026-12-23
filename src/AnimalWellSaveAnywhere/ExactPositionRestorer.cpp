#include "ExactPositionRestorer.h"
#include "GameAddresses.h"
#include "SavedPoint.h"
#include "Log.h"

#include <windows.h>
#include <cmath>

static int g_lastGameState = -1;
static bool g_pendingRestore = false;   // 已进入游戏，等读档落地动画结束再恢复
static DWORD g_enterGameTick = 0;       // 变成 game_state==4 的时刻

// 读档时的「恢复精确位置」：把 player_position(app+0x93670) 写成记录值。
// 只写 player_position 会被游戏的读档落地动画/每帧逻辑写回，必须同时持续把
// player_state(player+0x5D)=18（同版本 MAXWELL 的「鼠标传送」同款做法，见 docs/存档系统分析.md §7）。
//
// v0.2.2：v0.2.1 在 game_state 刚变 4 的瞬间就压 player_state=18 持续 1500ms，
// 会打断读档落地动画的 state 3 -> 0 状态机（偶发 state 留在 18 → 人物变快）。
// 现在等落地动画走完（>=800ms 且 state 回到 0）后再做 600ms 的 18 脉冲 + 250ms 写 0。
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

    // v0.2.3：恢复后偶尔会被游戏自己回落到默认出生点（(7,104) state=0，没飞）。没到位就重试，最多 3 轮。
    for (int attempt = 0; attempt < 3; ++attempt) {
        DWORD start = GetTickCount();
        while (GetTickCount() - start < 600) {
            *(float*)(player) = rec.x;
            *(float*)(player + 4) = rec.y;
            *(float*)(player + 8) = 0.0f;
            *(float*)(player + 12) = 0.0f;
            *(uint8_t*)(player + AppOffsets::PlayerState) = 18;
            Sleep(1);
        }
        // v0.2.3：游戏 func 322(0x140060a00) 用「玩家块影子模板」(0x142CD83F0) 做比对，存的是 ~player 块。
        // 我们把 state 写成 18 后影子变成 ~18=0xED，此时单写 state=0 会被它写回 18（偶发「人物飞/穿墙」）。
        // 先把影子的 state 字节同步成 0xFF(=~0)，再写 state=0 游戏就会接受（state 3 下落 → 0）。
        *(uint8_t*)(AppOffsets::PlayerBlockShadow + AppOffsets::PlayerState) = 0xFF;
        start = GetTickCount();
        while (GetTickCount() - start < 250) {
            *(uint8_t*)(player + AppOffsets::PlayerState) = 0;
            Sleep(1);
        }

        if (fabs(*(float*)(player) - rec.x) < 0.01f && fabs(*(float*)(player + 4) - rec.y) < 0.01f) break;
        if (*(uint8_t*)(player + AppOffsets::PlayerState) != 0) break;
        LogLine("[精确] 第 %d 次未到位 (%.2f, %.2f)，重试", attempt + 1, *(float*)(player), *(float*)(player + 4));
        Sleep(200);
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
    uint8_t st = *(uint8_t*)(app + AppOffsets::Player + AppOffsets::PlayerState);
    DWORD now = GetTickCount();

    if (gs == 4 && g_lastGameState != 4) {
        // 刚进入游戏：还是读档落地动画（state=3 → 0，约 0.72s），先等它自然结束。
        // 注意：动画期间 player_state 有短暂 0 的瞬间，不能用「见到 0」判断，必须等够时间。
        g_pendingRestore = true;
        g_enterGameTick = now;
    }
    if (gs == 4 && g_pendingRestore && (DWORD)(now - g_enterGameTick) >= 800 && st == 0) {
        // 落地动画已走完（>0.72s）且状态回到 0：此时再做精确位置恢复。
        g_pendingRestore = false;
        TryRestore(app);
    }
    if (gs != 4) g_pendingRestore = false;
    g_lastGameState = gs;
}

void ResetExactPositionRestorer() { g_lastGameState = -1; g_pendingRestore = false; g_enterGameTick = 0; }
