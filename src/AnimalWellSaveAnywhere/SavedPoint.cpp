#include "SavedPoint.h"
#include "Log.h"

#include <windows.h>
#include <cstdio>
#include <cstring>
#include <string>

static const uint32_t kMagic = 0x50535741;  // 'AWSP' little-endian
static const uint32_t kVersion = 1;

#pragma pack(push, 1)
struct SavedPointFile {
    uint32_t magic;
    uint32_t version;
    int32_t  slot;
    int32_t  roomX;
    int32_t  roomY;
    float    x;
    float    y;
};
#pragma pack(pop)

static std::wstring PointPath() {
    wchar_t buf[MAX_PATH * 2] = {0};
    DWORD n = GetModuleFileNameW(nullptr, buf, (DWORD)(sizeof(buf) / sizeof(buf[0])));
    std::wstring s(buf, n);
    size_t p = s.find_last_of(L"\\/");
    std::wstring dir = (p == std::wstring::npos) ? std::wstring(L".") : s.substr(0, p);
    return dir + L"\\AnimalWellSaveAnywhere.pos";
}

bool SaveSavedPoint(const SavedPoint& point) {
    SavedPointFile f = { kMagic, kVersion, point.slot, point.roomX, point.roomY, point.x, point.y };
    FILE* fp = _wfopen(PointPath().c_str(), L"wb");
    if (!fp) { LogLine("[精确] 写位置记录失败"); return false; }
    size_t n = fwrite(&f, sizeof(f), 1, fp);
    fclose(fp);
    return n == 1;
}

bool LoadSavedPoint(SavedPoint* out) {
    if (!out) return false;
    FILE* fp = _wfopen(PointPath().c_str(), L"rb");
    if (!fp) return false;
    SavedPointFile f;
    memset(&f, 0, sizeof(f));
    size_t n = fread(&f, sizeof(f), 1, fp);
    fclose(fp);
    if (n != 1 || f.magic != kMagic || f.version != kVersion) return false;
    out->slot = f.slot; out->roomX = f.roomX; out->roomY = f.roomY;
    out->x = f.x; out->y = f.y;
    return true;
}

bool ClearSavedPoint() {
    return DeleteFileW(PointPath().c_str()) != 0;
}
