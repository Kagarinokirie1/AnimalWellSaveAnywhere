#include "SaveService.h"
#include "GameAddresses.h"
#include "Config.h"
#include "Log.h"
#include "ExactPositionRestorer.h"

#include <windows.h>

static volatile LONG g_saving = 0;

static bool SaveNowImpl() {
    if (!g_addrs.slotsGlobal || !g_addrs.saveGame) {
        LogLine("[存档] 地址未解析，无法存档");
        return false;
    }
    uintptr_t app = *(uintptr_t*)g_addrs.slotsGlobal;
    if (!app) { LogLine("[存档] ApplicationState 指针为空（游戏还没初始化完？）"); return false; }

    int state = *(int*)(app + AppOffsets::SaveState);
    if (state == 1) { LogLine("[存档] 存档状态=1（进行中），忽略这次热键"); return false; }

    // 只在真正的游戏进行中（GameState==4）才允许存档。
    // 主菜单时 ApplicationState 里的 player 数据是空的（room=0,0），若照常写 save_position 会把存档写坏。
    int gameState = *(int*)(app + AppOffsets::GameState);
    if (gameState != 4) {
        LogLine("[存档] 当前游戏状态=%d，不是游戏进行中（4），忽略这次热键", gameState);
        return false;
    }

    uint8_t slot = *(uint8_t*)(app + AppOffsets::CurrentSlot);
    if (slot > 2) { LogLine("[存档] 非法槽位 %u，忽略", (unsigned)slot); return false; }

    uintptr_t slotPtr = app + AppOffsets::SlotArray + (uintptr_t)AppOffsets::SlotSize * slot;
    S32Vec2 room = *(S32Vec2*)(app + AppOffsets::Player + AppOffsets::PlayerRoom);

    // 原版存档只存房间坐标；同时把精确坐标记到 AnimalWellSaveAnywhere.pos，读档后恢复位置用。
    CaptureSavedPointForSave(app);

    if (g_config.setSpawnToCurrentRoom) {
        *(S32Vec2*)(slotPtr + AppOffsets::SavePosition) = room;
    }

    typedef void (*SaveGameFn)();
    SaveGameFn saveGame = (SaveGameFn)g_addrs.saveGame;
    saveGame();

    LogLine("[存档] 已随时存档：slot=%u 房间=(%d,%d) setSpawn=%d 状态=%d",
            (unsigned)slot, room.x, room.y, (int)g_config.setSpawnToCurrentRoom,
            *(int*)(app + AppOffsets::SaveState));
    return true;
}

bool SaveNow() {
    if (InterlockedCompareExchange(&g_saving, 1, 0) != 0) return false;
    bool ok = SaveNowImpl();
    InterlockedExchange(&g_saving, 0);
    return ok;
}
