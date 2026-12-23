#include "PatternScanner.h"

#include <cstring>
#include <vector>

static int HexVal(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static bool IsSpace(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

const uint8_t* FindPattern(const uint8_t* base, size_t size, const char* pattern) {
    if (!base || !pattern || size == 0) return nullptr;

    std::vector<uint8_t> bytes;
    std::vector<uint8_t> mask;
    const char* p = pattern;
    while (*p) {
        while (*p && IsSpace(*p)) ++p;
        if (!*p) break;
        if (p[0] == '?' && p[1] == '?') {
            bytes.push_back(0); mask.push_back(0); p += 2;
        } else {
            int hi = HexVal(p[0]); int lo = (p[1] ? HexVal(p[1]) : -1);
            if (hi < 0 || lo < 0) return nullptr;
            bytes.push_back((uint8_t)((hi << 4) | lo)); mask.push_back(1); p += 2;
        }
    }
    if (bytes.empty() || bytes.size() > size) return nullptr;

    const size_t n = bytes.size();
    for (size_t i = 0; i + n <= size; ++i) {
        size_t j = 0;
        for (; j < n; ++j) {
            if (mask[j] && base[i + j] != bytes[j]) break;
        }
        if (j == n) return base + i;
    }
    return nullptr;
}

uintptr_t FindFunctionStart(uintptr_t address, uintptr_t minAddress) {
    uintptr_t off = address & ~(uintptr_t)0xF;
    for (int i = 0; i < 0x100 && off > minAddress; ++i) {
        if (*(const uint8_t*)(off - 1) == 0xCC) return off;
        off -= 0x10;
    }
    return 0;
}
