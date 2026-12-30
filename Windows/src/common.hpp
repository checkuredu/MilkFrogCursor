#pragma once
#define UNICODE 1
#define _UNICODE 1
#define NOMINMAX
#define OEMRESOURCE
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <shlwapi.h>
#include <shlobj.h>
#include <shellapi.h>
#include <commdlg.h>
#include <gdiplus.h>
#include <dwmapi.h>
#include <cstdint>
#include <cstdio>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>
#include <memory>
#include <algorithm>
#include <io.h>
#include <fcntl.h>
// The Mac header is also used verbatim by the workshop's source templates.
// Its C-only profilePlan helper uses int initializers in a byte aggregate.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wc++11-narrowing"
#include "../../Sources/Settings.h"
#pragma clang diagnostic pop
using namespace Gdiplus;
using std::vector;
using std::wstring;
using Bytes = vector<BYTE>;
using ImagePtr = std::shared_ptr<Bitmap>;

constexpr wchar_t AppName[] = L"爪爪光标";
constexpr wchar_t WinClass[] = L"ZhuaZhuaCursor.Win32.v1";
constexpr int custom = ProfileCount, banks = ProfileCount + 1, packBase = Imported + 1;
constexpr int order[] = {Arrow, Text, Finger, Busy, Horizontal, Vertical, Diagonal, Mirror};
constexpr const wchar_t* profiles[] = {L"小奶蛙", L"美叽", L"大鼠", L"双鼠搭档", L"黏糕动画", L"黏糕写实"};
constexpr const wchar_t* scenes[] = {L"普通指针", L"文本选择", L"忙碌等待", L"斜向缩放 ↘",
                                     L"左右缩放", L"链接指针", L"上下缩放", L"斜向缩放 ↗"};
constexpr const wchar_t* keys[] = {L"Arrow",      L"Text",   L"Busy",     L"Diagonal",
                                   L"Horizontal", L"Finger", L"Vertical", L"Mirror"};
constexpr const wchar_t* labels[] = {
    L"伸爪爪",     L"刷手机",   L"闹脾气",   L"困扁了",   L"趴一会",     L"棒棒糖",   L"举高高",   L"星星眼",
    L"生闷气",     L"斜眼看",   L"满头问号", L"戴眼镜",   L"躺平了",     L"敬个礼",   L"哭唧唧",   L"送你花",
    L"叠叠乐",     L"抱箭头",   L"托腮思考", L"捧腹大笑", L"斜举箭头 ↘", L"拉伸箭头", L"伸手一指", L"爬杆",
    L"斜举箭头 ↗", L"抱住箭头", L"探头读字", L"蜷起来睡", L"斜趴 ↘",     L"双爪扒住", L"肉垫击掌", L"爬竖杆",
    L"斜趴 ↗",     L"乖乖坐",   L"翻肚睡",   L"抱住箭头", L"探头读字",   L"蜷起来睡", L"斜趴 ↘",   L"双爪扒住",
    L"肉垫击掌",   L"爬竖杆",   L"斜趴 ↗",   L"乖乖坐",   L"翻肚睡",     L"一起读字", L"同坐泳圈", L"滑滑梯",
    L"一起躺平",   L"分享糖果", L"举高高",   L"送你一朵", L"系统原样",   L"自选图片"};
static_assert(sizeof(labels) / sizeof(labels[0]) == packBase && ArtworkCount == 52);
static int preset(int bank, int role) {
    return bank == custom ? packBase + role : profilePose(bank, role);
}
static int family(int pose, int fallback) {
    return pose < ArtworkCount ? artProfile(pose) : pose >= packBase ? custom : fallback;
}
static int logicalSize(int base, int role, int overrideSize) {
    return overrideSize ? overrideSize : defaultPoints(base, role);
}
static int pixels(int size, UINT dpi) {
    return std::clamp(MulDiv(size, dpi, 96), 12, 256);
}
static int coordinate(int x, int side) {
    return std::clamp((x * side + 5000) / 10000, 0, side - 1);
}
static wstring number(int value) {
    wchar_t b[24];
    swprintf(b, 24, L"%d", value);
    return b;
}
static bool readBytes(const wstring& path, Bytes& out, DWORD maxSize) {
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                           FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    BY_HANDLE_FILE_INFORMATION st{};
    bool ok = GetFileInformationByHandle(f, &st) && GetFileType(f) == FILE_TYPE_DISK &&
              !(st.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)) &&
              !st.nFileSizeHigh && st.nFileSizeLow > 0 && st.nFileSizeLow <= maxSize;
    if (ok) {
        out.resize(st.nFileSizeLow);
        DWORD n;
        ok = ReadFile(f, out.data(), st.nFileSizeLow, &n, nullptr) && n == out.size();
    }
    CloseHandle(f);
    return ok;
}
static bool writeStdout(const void* buf, DWORD n) {
    HANDLE f = GetStdHandle(STD_OUTPUT_HANDLE);
    auto p = static_cast<const BYTE*>(buf);
    while (n) {
        DWORD count = 0;
        if (!WriteFile(f, p, n, &count, nullptr) || !count) return false;
        p += count;
        n -= count;
    }
    return true;
}
static bool report(const char* s) {
    return writeStdout(s, (DWORD)strlen(s));
}
