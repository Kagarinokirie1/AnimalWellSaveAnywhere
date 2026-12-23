#include "ExactPositionRestorer.h"
#include "GameAddresses.h"
#include "SavedPoint.h"
#include "Log.h"

#include <windows.h>
#include <cmath>

static int g_lastGameState = -1;
static bool g_pendingRestore = false;   // 已进入游戏，等读档落地动画结束再恢复
static DWORD g_enterGameTick = 0;       // 变成 game_state==4 的时刻

// 读档时的「恢复精确位置」。
// v0.2.4：不再用 player_state=18 的脉冲（那会让角色进入「无重力+穿墙飞行」态，肉眼可见半秒）。
// 改为走「玩家块影子模板」：游戏 func 322(0x140060a00) 会拿 0x142CD83F0 的 ~player 快照逐字节比对，
// 与模板不一致的字节会被写回 ~模板（这也是为什么只写 player_position 会被弹回）。
// 把影子的 pos/vel 16 字节也同步成 ~目标值，再写 player_position=目标值 → 游戏接受（~player == 模板）。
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

    for (int attempt = 0; attempt < 3; ++attempt) {
        float f[4] = { rec.x, rec.y, 0.0f, 0.0f };
        const unsigned char* tb = (const unsigned char*)f;
        unsigned char* tpl = (unsigned char*)(AppOffsets::PlayerBlockShadow);
        for (int i = 0; i < 16; ++i) tpl[i] = (unsigned char)(tb[i] ^ 0xFF);
        *(float*)(player) = rec.x;
        *(float*)(player + 4) = rec.y;
        *(float*)(player + 8) = 0.0f;
        *(float*)(player + 12) = 0.0f;
        Sleep(30);
        if (fabs(*(float*)(player) - rec.x) < 0.01f && fabs(*(float*)(player + 4) - rec.y) < 0.01f) break;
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
        g_pendingRestore = true;
        g_enterGameTick = now;
    }
    if (gs == 4 && g_pendingRestore && (DWORD)(now - g_enterGameTick) >= 800 && st == 0) {
        g_pendingRestore = false;
        TryRestore(app);
    }
    if (gs != 4) g_pendingRestore = false;
    g_lastGameState = gs;
}

void ResetExactPositionRestorer() { g_lastGameState = -1; g_pendingRestore = false; g_enterGameTick = 0; }
