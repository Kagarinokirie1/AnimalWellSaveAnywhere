#include "GameAddresses.h"
#include "PatternScanner.h"
#include "Log.h"

#include <windows.h>
#include <cstring>

GameAddresses g_addrs = {0, 0};

// slots 全局指针的引用点：0x14005117E（RVA 0x5117E）。
static const char* kSlotsPattern =
    "48 8B 05 ?? ?? ?? ?? 48 8B ?? ?? ?? ?? ?? 48 89 8C 1F EC 05 00 00";

// save_game 函数内 0x140074F6C 的特征（mov [rdx+0x75480],1 ; add rdx,0x400）。
static const char* kSaveGamePattern =
    "C7 82 80 54 07 00 01 00 00 00 48 81 C2 00 04 00 00";

bool ResolveGameAddresses() {
    HMODULE mod = GetModuleHandleW(nullptr);
    if (!mod) { LogLine("[地址] GetModuleHandleW(NULL) 失败"); return false; }
    const uint8_t* base = (const uint8_t*)mod;

    const IMAGE_DOS_HEADER* dos = (const IMAGE_DOS_HEADER*)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) {
        LogLine("[地址] DOS 头签名错误"); return false;
    }
    const IMAGE_NT_HEADERS64* nt = (const IMAGE_NT_HEADERS64*)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) {
        LogLine("[地址] NT 头签名错误"); return false;
    }
    const size_t imageSize = nt->OptionalHeader.SizeOfImage;

    // 1) g_application_state 全局指针（指令中 RIP 相对 disp32 的地址）。
    const uint8_t* hit = FindPattern(base, imageSize, kSlotsPattern);
    if (!hit) { LogLine("[地址] 找不到 slots 特征：可能游戏版本不是 1.0.0.20"); return false; }
    int32_t disp = 0;
    memcpy(&disp, hit + 3, sizeof(disp));
    uintptr_t slotsGlobal = (uintptr_t)hit + 7 + (intptr_t)disp;
    if (slotsGlobal < (uintptr_t)base || slotsGlobal + sizeof(uintptr_t) > (uintptr_t)base + imageSize) {
        LogLine("[地址] slots 全局地址越界：%p", (void*)slotsGlobal); return false;
    }

    // 2) save_game 函数入口（从特征处按 0xCC 填充回退）。
    hit = FindPattern(base, imageSize, kSaveGamePattern);
    if (!hit) { LogLine("[地址] 找不到 save_game 特征：可能游戏版本不是 1.0.0.20"); return false; }
    uintptr_t funcStart = FindFunctionStart((uintptr_t)hit, (uintptr_t)base);
    if (!funcStart) { LogLine("[地址] save_game 函数起点回退失败（命中 %p）", (const void*)hit); return false; }

    g_addrs.slotsGlobal = slotsGlobal;
    g_addrs.saveGame = funcStart;
    LogLine("[地址] slots 全局=%p  save_game=%p（特征命中 %p）",
            (void*)slotsGlobal, (void*)funcStart, (const void*)hit);
    return true;
}
