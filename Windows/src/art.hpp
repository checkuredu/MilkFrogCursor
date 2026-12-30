#pragma once
#include "manifest.hpp"

static bool pngBytes(Bitmap& image, Bytes& out) {
    constexpr CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e}};
    IStream* stream = nullptr;
    if (FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &stream))) return false;
    STATSTG st{};
    bool ok = image.Save(stream, &png, nullptr) == Ok && SUCCEEDED(stream->Stat(&st, STATFLAG_NONAME)) &&
              st.cbSize.QuadPart > 0 && st.cbSize.QuadPart <= 16 * 1024 * 1024 &&
              SUCCEEDED(stream->Seek({}, STREAM_SEEK_SET, nullptr));
    if (ok) {
        out.resize(st.cbSize.LowPart);
        ULONG n = 0;
        ok = SUCCEEDED(stream->Read(out.data(), (ULONG)out.size(), &n)) && n == out.size();
    }
    stream->Release();
    return ok;
}
static void quality(Graphics& g) {
    g.SetPageUnit(UnitPixel);
    g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
}
static ImagePtr square(Bitmap& src, int side) {
    int w = src.GetWidth(), h = src.GetHeight();
    if (!w || !h) return {};
    ImagePtr out(new Bitmap(side, side, PixelFormat32bppPARGB));
    if (out->GetLastStatus() != Ok) return {};
    Graphics g(out.get());
    quality(g);
    g.Clear(Color(0, 0, 0, 0));
    g.SetCompositingMode(CompositingModeSourceCopy);
    float k = float(side) / std::max(w, h);
    if (g.DrawImage(&src, RectF((side - w * k) / 2, (side - h * k) / 2, w * k, h * k), 0.f, 0.f, float(w),
                    float(h), UnitPixel) != Ok)
        return {};
    return out;
}
static bool visible(Bitmap& image, bool requireAlpha = false) {
    BitmapData data{};
    Rect rect(0, 0, image.GetWidth(), image.GetHeight());
    if (image.LockBits(&rect, ImageLockModeRead, PixelFormat32bppPARGB, &data) != Ok) return false;
    int ink = 0, clear = 0;
    for (int y = 0; y < rect.Height; y++) {
        auto row = (BYTE*)data.Scan0 + y * data.Stride;
        for (int x = 0; x < rect.Width; x++) {
            BYTE a = row[4 * x + 3];
            ink += (a >= 32);
            clear += (a < 16);
        }
    }
    image.UnlockBits(&data);
    return ink >= 3 && (!requireAlpha || clear >= 4);
}
static ImagePtr decode(const BYTE* data, size_t len, bool pack = false) {
    if (!data || len < 32 || len > 16 * 1024 * 1024 || memcmp(data, "\x89PNG\r\n\x1a\n", 8) ||
        memcmp(data + 12, "IHDR", 4))
        return {};
    for (int start : {16, 20}) {
        unsigned size = 0;
        for (int j = 0; j < 4; j++) size = size * 256 + data[start + j];
        if (!size || size > 4096) return {};
    }
    IStream* stream = SHCreateMemStream(data, (UINT)len);
    if (!stream) return {};
    ImagePtr out;
    {
        Bitmap image(stream);
        if (image.GetLastStatus() == Ok && (!pack || image.GetWidth() == image.GetHeight()))
            out = square(image, 200);
    }
    stream->Release();
    if (!out || !visible(*out, pack)) return {};
    return out;
}
struct Graphic {
    ImagePtr image;
    int x = 0, y = 0; // Fraction of side in ten-thousandths, top left origin.
    Bytes encoded;    // Only used for user imports.
    bool load(const Bytes& bytes, bool pack, int tx = 100, int ty = 100) {
        image = decode(bytes.data(), bytes.size(), pack);
        x = tx * 50;
        y = ty * 50;
        return image && pngBytes(*image, encoded);
    }
};
struct Collection {
    Bytes json;
    Character meta;
    Graphic art[PoseCount];
    bool valid() const { return !json.empty(); }
    bool read(const wstring& file, wstring& error) {
        size_t slash = file.find_last_of(L"\\/");
        if (slash == wstring::npos || _wcsicmp(file.c_str() + slash + 1, L"character.json") ||
            !readBytes(file, json, 65536) || !Reader{}.parse(json.data(), (int)json.size(), meta)) {
            error = L"请选择角色包中有效的 character.json，检查八个场景、署名和 0–199 范围内的点击位置。";
            return false;
        }
        for (int i = 0; i < PoseCount; i++) {
            Bytes png;
            wstring name = wstring(keys[i]) + L".png";
            if (!readBytes(file.substr(0, slash + 1) + name, png, 16 * 1024 * 1024) ||
                !art[i].load(png, true, meta.x[i], meta.y[i])) {
                error = name + L" 缺失或格式不正确。请用不超过 4096 像素、16 MB 的正方形透明 PNG。";
                return false;
            }
        }
        return true;
    }
};
struct Tile {
    uint32_t pos, size;
    uint16_t x, y;
};
static_assert(sizeof(Tile) == 12);
struct Catalog {
    const BYTE* resource = nullptr;
    DWORD length = 0;
    Tile tiles[ArtworkCount][PoseCount]{};
    Graphic cache[ArtworkCount][PoseCount];
    bool open() {
        HRSRC entry = FindResourceW(nullptr, MAKEINTRESOURCEW(201), RT_RCDATA);
        if (!entry) return false;
        length = SizeofResource(nullptr, entry);
        resource = (const BYTE*)LockResource(LoadResource(nullptr, entry));
        if (!resource || length < sizeof(tiles) + 4 || memcmp(resource, "PAW2", 4)) return false;
        memcpy(tiles, resource + 4, sizeof(tiles));
        for (auto& row : tiles)
            for (auto t : row)
                if (t.pos < sizeof(tiles) + 4 || t.pos >= length || !t.size || t.size > length - t.pos ||
                    t.x >= 10000 || t.y >= 10000)
                    return false;
        return true;
    }
    Graphic* fetch(int p, int r) {
        if (p < 0 || p >= ArtworkCount || r < 0 || r >= PoseCount) return nullptr;
        if (p >= Pair) r = 0;
        Graphic& a = cache[p][r];
        if (!a.image) {
            Tile t = tiles[p][r];
            a.x = t.x;
            a.y = t.y;
            a.image = decode(resource + t.pos, t.size);
        }
        return a.image ? &a : nullptr;
    }
};
struct Choice {
    BYTE pose = 0, size = 0;
};
struct Plan {
    BYTE base = StandardPoints;
    Choice data[PoseCount];
    void reset(int b) {
        base = StandardPoints;
        for (int r = 0; r < PoseCount; r++) data[r] = {(BYTE)preset(b, r), 0};
    }
    int size(int r) const { return logicalSize(base, r, data[r].size); }
};
struct Settings {
    int selected = PairProfile, scene = Arrow;
    Plan plans[banks];
    Collection collection;
    Graphic imports[banks][PoseCount];
    Settings() {
        for (int b = 0; b < banks; b++) plans[b].reset(b);
    }
    Plan& plan() { return plans[selected]; }
    Choice& choice() { return plan().data[scene]; }
    wstring profileName(int b) const {
        return b == custom ? (collection.valid() ? collection.meta.name : L"导入系列") : profiles[b];
    }
    wstring title(int p) const { return p >= packBase ? collection.meta.titles[p - packBase] : labels[p]; }
    Graphic* graphic(Catalog& db, int p, int r) {
        if (p == Imported) return &imports[selected][r];
        if (p >= packBase) return collection.valid() ? &collection.art[p - packBase] : nullptr;
        return db.fetch(p, r);
    }
    // A versioned snapshot. All imports are normalized PNGs and are written
    // in the same atomic transaction as their coordinates and assignments.
    Bytes serialize() const {
        Bytes buf = {'P', 'A', 'W', '3', (BYTE)selected, (BYTE)scene};
        auto blob = [&](const Bytes& data) {
            for (int i = 0; i < 4; i++) buf.push_back(BYTE(data.size() >> (i * 8)));
            buf.insert(buf.end(), data.begin(), data.end());
        };
        blob(collection.json);
        if (collection.valid())
            for (auto& a : collection.art) blob(a.encoded);
        for (int b = 0; b < banks; b++) {
            auto& p = plans[b];
            buf.push_back(p.base);
            for (int r = 0; r < PoseCount; r++) {
                auto& a = imports[b][r];
                auto cell = p.data[r];
                buf.push_back(cell.pose);
                buf.push_back(cell.size);
                buf.push_back(BYTE(a.x / 50));
                buf.push_back(BYTE(a.y / 50));
                blob(a.encoded);
            }
        }
        return buf;
    }
    bool parse(const Bytes& buf) {
        if (buf.size() < 10 || memcmp(buf.data(), "PAW3", 4)) return false;
        selected = buf[4];
        scene = buf[5];
        if (selected >= banks || scene >= PoseCount) return false;
        size_t at = 6;
        auto blob = [&](Bytes& data, size_t limit) {
            if (buf.size() - at < 4) return false;
            uint32_t n;
            memcpy(&n, buf.data() + at, 4);
            at += 4;
            if (n > limit || n > buf.size() - at) return false;
            data.assign(buf.data() + at, buf.data() + at + n);
            at += n;
            return true;
        };
        if (!blob(collection.json, 65536)) return false;
        if (collection.valid()) {
            auto& m = collection.meta;
            if (!Reader{}.parse(collection.json.data(), (int)collection.json.size(), m)) return false;
            for (int i = 0; i < PoseCount; i++) {
                auto& a = collection.art[i];
                a.x = m.x[i] * 50;
                a.y = m.y[i] * 50;
                if (!blob(a.encoded, 256 * 1024) ||
                    !(a.image = decode(a.encoded.data(), a.encoded.size(), true)))
                    return false;
            }
        } else if (selected == custom)
            return false;
        for (int b = 0; b < banks; b++) {
            auto& p = plans[b];
            if (buf.size() == at || buf[at] < MinPoints || buf[at] > MaxPoints) return false;
            p.base = buf[at++];
            for (int r = 0; r < PoseCount; r++) {
                if (buf.size() - at < 4) return false;
                auto& a = imports[b][r];
                Choice& c = p.data[r];
                c = {buf[at], buf[at + 1]};
                a.x = buf[at + 2] * 50;
                a.y = buf[at + 3] * 50;
                at += 4;
                if (c.pose >= packBase + PoseCount ||
                    (b != custom && c.pose >= packBase && !collection.valid()) ||
                    (c.size && (c.size < MinPoints || c.size > MaxPoints)) || a.x >= 10000 || a.y >= 10000 ||
                    !blob(a.encoded, 256 * 1024))
                    return false;
                if (!a.encoded.empty() && !(a.image = decode(a.encoded.data(), a.encoded.size()))) return false;
                if (c.pose == Imported && !a.image) return false;
            }
        }
        return at == buf.size();
    }
};
static wstring settingsPath() {
    wchar_t dir[MAX_PATH];
    if (FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, dir))) return {};
    return wstring(dir) + L"\\ZhuaZhuaCursor";
}
static bool saveSettings(const Settings& prefs) {
    wstring dir = settingsPath();
    if (dir.empty() || (!CreateDirectoryW(dir.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS))
        return false;
    wstring dest = dir + L"\\settings.paw", tmp = dest + L"." + number(GetCurrentProcessId()) + L".tmp";
    Bytes data = prefs.serialize();
    DWORD n = 0;
    HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    bool ok =
        WriteFile(h, data.data(), (DWORD)data.size(), &n, nullptr) && n == data.size() && FlushFileBuffers(h);
    CloseHandle(h);
    if (ok && MoveFileExW(tmp.c_str(), dest.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return true;
    DeleteFileW(tmp.c_str());
    return false;
}
