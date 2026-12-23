#pragma once

#include <cstddef>
#include <cstdint>

// 在 [base, base + size) 内查找十六进制字节特征（?? 为任意字节的通配）。
// 返回第一个命中的地址；没有命中返回 nullptr。
const uint8_t* FindPattern(const uint8_t* base, size_t size, const char* pattern);

// 从命中地址按 16 字节对齐回退，找 0xCC 填充边界（函数起点）。
// minAddress 为可回退的下界，越界返回 0。
uintptr_t FindFunctionStart(uintptr_t address, uintptr_t minAddress);
