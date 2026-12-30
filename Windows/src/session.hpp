#pragma once
#include "art.hpp"

struct Slot {
    DWORD id;
    int role;
};
// Keep Help, Precision, Move, Pen and Unavailable under Windows control.
static constexpr Slot slots[] = {{OCR_NORMAL, Arrow},      {OCR_IBEAM, Text},        {OCR_WAIT, Busy},
                                 {OCR_SIZENWSE, Diagonal}, {OCR_SIZEWE, Horizontal}, {OCR_HAND, Finger},
                                 {OCR_SIZENS, Vertical},   {OCR_SIZENESW, Mirror},   {OCR_APPSTARTING, Busy}};
static HCURSOR makeHandle(Graphic& a, int side) {
    if (!a.image || side < 1 || side > 256) return nullptr;
    auto scaled = square(*a.image, side);
    if (!scaled) return nullptr;
    BITMAPINFO info{};
    auto& h = info.bmiHeader;
    h.biSize = sizeof(h);
    h.biWidth = side;
    h.biHeight = -side;
    h.biPlanes = 1;
    h.biBitCount = 32;
    h.biCompression = BI_RGB;
    void* pixels = nullptr;
    HBITMAP color = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
    if (!color) return nullptr;
    BitmapData data{};
    Rect rc(0, 0, side, side);
    HCURSOR result = nullptr;
    if (scaled->LockBits(&rc, ImageLockModeRead, PixelFormat32bppPARGB, &data) == Ok) {
        int stride = ((side + 15) / 16) * 2;
        vector<BYTE> mask(side * stride, 0);
        for (int y = 0; y < side; y++) {
            auto row = (BYTE*)data.Scan0 + y * data.Stride;
            memcpy((BYTE*)pixels + y * side * 4, row, side * 4);
            for (int x = 0; x < side; x++)
                if (!row[x * 4 + 3]) mask[y * stride + x / 8] |= BYTE(128 >> (x % 8));
        }
        scaled->UnlockBits(&data);
        HBITMAP mono = CreateBitmap(side, side, 1, 1, mask.data());
        if (mono) {
            ICONINFO ii{FALSE, (DWORD)coordinate(a.x, side), (DWORD)coordinate(a.y, side), mono, color};
            result = (HCURSOR)CreateIconIndirect(&ii);
            DeleteObject(mono);
        }
    }
    DeleteObject(color);
    return result;
}
static bool checkHandle(HCURSOR cursor, Graphic& a, int side) {
    ICONINFO i{};
    if (!cursor || !GetIconInfo(cursor, &i)) return false;
    BITMAP size{};
    bool ok = !i.fIcon && (int)i.xHotspot == coordinate(a.x, side) &&
              (int)i.yHotspot == coordinate(a.y, side) && GetObjectW(i.hbmColor, sizeof(size), &size) &&
              size.bmWidth == side && size.bmHeight == side && size.bmBitsPixel == 32;
    if (i.hbmMask) DeleteObject(i.hbmMask);
    if (i.hbmColor) DeleteObject(i.hbmColor);
    return ok;
}
static bool reloadScheme() {
    return SystemParametersInfoW(SPI_SETCURSORS, 0, nullptr, 0) != FALSE;
}

// A child runs this loop only in desktop mode. It inherits just the read
// end of an anonymous pipe. It blocks until the UI exits or crashes.
static int watch(HANDLE pipe, HANDLE ready) {
    if (!pipe || GetFileType(pipe) != FILE_TYPE_PIPE || !ready || !SetEvent(ready)) return 2;
    CloseHandle(ready);
    char b = 0;
    DWORD n = 0;
    bool armed = false;
    while (ReadFile(pipe, &b, 1, &n, nullptr) && n == 1) {
        if (b == 'A')
            armed = true;
        else if (b == 'D')
            armed = false;
        else
            break;
    }
    CloseHandle(pipe);
    if (armed && !reloadScheme()) return 3;
    return 0;
}
class Desktop {
    HANDLE writer = nullptr, watcher = nullptr;
    bool send(char c) {
        DWORD n = 0;
        return writer && WriteFile(writer, &c, 1, &n, nullptr) && n == 1;
    }

  public:
    bool start() {
        if (writer) {
            CloseHandle(writer);
            writer = nullptr;
        }
        if (watcher) {
            CloseHandle(watcher);
            watcher = nullptr;
        }
        wchar_t exe[32768]{};
        if (!GetModuleFileNameW(nullptr, exe, 32768)) return false;
        SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
        HANDLE reader = nullptr;
        if (!CreatePipe(&reader, &writer, &sa, 0)) return false;
        HANDLE event = CreateEventW(&sa, TRUE, FALSE, nullptr);
        HANDLE inherited[] = {reader, event};
        bool ready = event && SetHandleInformation(writer, HANDLE_FLAG_INHERIT, 0) != FALSE;
        STARTUPINFOEXW startup{};
        startup.StartupInfo.cb = sizeof(startup);
        SIZE_T len = 0;
        InitializeProcThreadAttributeList(nullptr, 1, 0, &len);
        vector<BYTE> buffer(len);
        startup.lpAttributeList = (LPPROC_THREAD_ATTRIBUTE_LIST)buffer.data();
        bool initialized = ready && InitializeProcThreadAttributeList(startup.lpAttributeList, 1, 0, &len);
        ready = initialized &&
                UpdateProcThreadAttribute(startup.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                          inherited, sizeof(inherited), nullptr, nullptr);
        wchar_t id[64];
        swprintf(id, 64, L"%llu %llu", (unsigned long long)(uintptr_t)reader,
                 (unsigned long long)(uintptr_t)event);
        wstring cmd = wstring(L"\"") + exe + L"\" --guard " + id;
        PROCESS_INFORMATION process{};
        bool ok = ready && CreateProcessW(exe, cmd.data(), nullptr, nullptr, TRUE,
                                          EXTENDED_STARTUPINFO_PRESENT | CREATE_NO_WINDOW, nullptr, nullptr,
                                          &startup.StartupInfo, &process);
        if (initialized) DeleteProcThreadAttributeList(startup.lpAttributeList);
        CloseHandle(reader);
        if (ok) {
            watcher = process.hProcess;
            CloseHandle(process.hThread);
            HANDLE waitFor[] = {event, watcher};
            ok = WaitForMultipleObjects(2, waitFor, FALSE, 4000) == WAIT_OBJECT_0;
        }
        if (event) CloseHandle(event);
        if (!ok) {
            CloseHandle(writer);
            writer = nullptr;
            if (watcher) {
                CloseHandle(watcher);
                watcher = nullptr;
            }
        }
        return ok;
    }
    bool arm() { return watcher && WaitForSingleObject(watcher, 0) == WAIT_TIMEOUT && send('A'); }
    bool reload() { return reloadScheme(); }
    void disarm() { send('D'); }
    // SetSystemCursor consumes its input. Each slot has an independent handle.
    bool replace(HCURSOR cursor, DWORD id) { return SetSystemCursor(cursor, id) != FALSE; }
    bool alive() { return watcher && WaitForSingleObject(watcher, 0) == WAIT_TIMEOUT; }
    ~Desktop() {
        if (writer) CloseHandle(writer);
        if (watcher) {
            WaitForSingleObject(watcher, 1800);
            CloseHandle(watcher);
        }
    }
};

template <class Target> class Session {
    Target& desktop;
    unsigned applied = 0;

  public:
    bool active = false;
    explicit Session(Target& d) : desktop(d) {}
    bool restore() {
        if (!active) return true;
        if (!desktop.reload()) return false;
        desktop.disarm();
        active = false;
        applied = 0;
        return true;
    }
    bool apply(Catalog& db, Settings& s, UINT dpi) {
        constexpr int count = sizeof(slots) / sizeof(slots[0]);
        struct Handles {
            HCURSOR h[count]{};
            ~Handles() {
                for (auto item : h)
                    if (item) DestroyCursor(item);
            }
        } fresh;
        unsigned used = 0;
        for (int i = 0; i < count; i++) {
            int r = slots[i].role, p = s.plan().data[r].pose;
            if (p == SystemShape) continue;
            Graphic* a = s.graphic(db, p, r);
            if (!a || !(fresh.h[i] = makeHandle(*a, pixels(s.plan().size(r), dpi)))) return false;
            used |= 1u << i;
        }
        if (!used) return restore();
        if ((applied & ~used) && !restore()) return false;
        if (!desktop.arm()) return false;
        active = true;
        for (int i = 0; i < count; i++)
            if (fresh.h[i]) {
                HCURSOR owned = fresh.h[i];
                fresh.h[i] = nullptr;
                if (!desktop.replace(owned, slots[i].id)) {
                    restore();
                    return false;
                }
            }
        applied = used;
        return true;
    }
};
