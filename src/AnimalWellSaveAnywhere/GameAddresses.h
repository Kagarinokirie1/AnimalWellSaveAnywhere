#pragma once

#include <cstdint>

// 本机 Animal Well.exe 1.0.0.20 的地址解析结果（RVA 会随模块基址浮动，地址在运行时算）。
struct GameAddresses {
    uintptr_t slotsGlobal;  // &g_application_state：8 字节，指向 ApplicationState
    uintptr_t saveGame;     // save_game 函数地址
};

extern GameAddresses g_addrs;

// 重新在 .text 上做特征扫描。成功返回 true，并把结果写进 g_addrs。
bool ResolveGameAddresses();

// ApplicationState（*(uintptr_t*)g_addrs.slotsGlobal）的字段偏移。
namespace AppOffsets {
enum : uintptr_t {
    CurrentSlot  = 0x40C,   // uint8  当前存档槽位
    SlotArray    = 0x418,   // Slot[3] 起始
    SlotSize     = 0x27010, // 单个 Slot 的大小
    SavePosition = 0x1D4,   // S32Vec2  slot 内：save_data.save_position
    Player       = 0x93670, // Player 数据起点（player_pos 在 +0，FVec2 两个 float）
    PlayerRoom   = 0x20,    // S32Vec2  player 内：玩家当前房间坐标
    PlayerState  = 0x5D,    // uint8    player 内：玩家状态（18=可被直接改坐标的自由飞行态）
    PlayerBlockShadow = 0x142CD83F0, // func 322(0x140060a00) 的玩家块影子模板(0x8958 字节，存的是 ~player 块)。
                                     // 写完 player_state=18 后影子也变 ~18=0xED；要写回 0 需先把影子 [0x5D] 改成 0xFF(=~0)。
    SaveState    = 0x75480, // int32   存档状态：0 空闲 / 1 保存中 / 2 完成
    GameState    = 0x754CC   // int32   游戏状态：1=主菜单；4=游戏中（switch 有 1..5 五个分支）
};
}

struct S32Vec2 { int32_t x; int32_t y; };
