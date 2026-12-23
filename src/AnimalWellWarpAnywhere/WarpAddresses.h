#pragma once
#include <cstdint>

struct WarpAddresses {
    uintptr_t slotsGlobal;  // &g_application_state（8字节指针 → ApplicationState）
    uintptr_t warpPatch;    // MAXWELL 的 "warp" 补丁点：1 字节 0x75 -> 0xEB（强制走 warp 分支）
};
extern WarpAddresses g_waddrs;
bool ResolveWarpAddresses();

namespace WarpOff {
enum : uintptr_t {
    Player        = 0x93670,   // ApplicationState 内 player 起点
    PlayerRoom    = 0x20,      // S32Vec2 player_room
    PlayerState   = 0x5D,      // uint8 player_state（18=自由飞行/warp 态）
    WarpRoom      = 0x34,      // S32Vec2  （MAXWELL: warp_room）
    WarpPosition  = 0x3C,      // S32Vec2  （warp_position，像素 0..320 x 0..180）
    WarpMap       = 0x44,      // int32    （warp_map / layer）
    GameState     = 0x754CC,   // int32  4=游戏中
};
}

// 玩家块影子模板（func 322 用）：0x142CD83F0，0x8958 字节，存的是 ~player 块的快照。
// 改 player 块里任何字节前先把它改成 ~新值，否则会被写回（见 WarpEngine.cpp 注释）。
const uintptr_t kPlayerBlockShadow = 0x142CD83F0;
