#pragma once
#include "view.hpp"

// Never construct Window or Desktop in this branch. No file, preference,
// tray, monitor, screen capture, or system cursor access. Only the EXE's
// resources, private bitmaps, temporary cursor handles and stdout are used.
struct FakeDesktop {
    int calls = 0, reloads = 0, failAt = -1;
    bool armed = false;
    bool arm() {
        armed = true;
        return true;
    }
    void disarm() { armed = false; }
    bool reload() {
        reloads++;
        return true;
    }
    bool replace(HCURSOR handle, DWORD id) {
        DestroyCursor(handle);
        ++calls;
        return id != 0 && armed && calls != failAt;
    }
};
static bool example(UI& ui) {
    HRSRC entry = FindResourceW(nullptr, MAKEINTRESOURCEW(202), RT_RCDATA);
    if (!entry) return false;
    auto p = (const BYTE*)LockResource(LoadResource(nullptr, entry));
    DWORD n = SizeofResource(nullptr, entry);
    Collection& pack = ui.prefs.collection;
    if (!Reader{}.parse(p, n, pack.meta)) return false;
    pack.json.assign(p, p + n);
    for (int i = 0; i < PoseCount; i++) {
        auto* a = ui.db.fetch(preset(ToonProfile, i), i);
        Bytes buf;
        if (!a || !pngBytes(*a->image, buf) || !pack.art[i].load(buf, true, pack.meta.x[i], pack.meta.y[i]))
            return false;
    }
    return true;
}
#define CHECK(expr)                                                                                            \
    do {                                                                                                       \
        if (!(expr)) {                                                                                         \
            report("FAIL " #expr "\n");                                                                        \
            return 1;                                                                                          \
        }                                                                                                      \
    } while (false)
static int testApp(const wchar_t* mode) {
    UI ui;
    if (!ui.db.open()) {
        report("Invalid catalog\n");
        return 1;
    }
    Settings& s = ui.prefs;
    bool render = mode != nullptr;
    if (render) {
        if (!wcscmp(mode, L"--dark")) {
            ui.dark = true;
            s.selected = ToonProfile;
            s.scene = Finger;
        } else if (!wcscmp(mode, L"--editor")) {
            s.selected = PhotoProfile;
            ui.editing = true;
            auto* g = ui.db.fetch(preset(PhotoProfile, Arrow), Arrow);
            if (!g) return 1;
            ui.draft = *g;
        } else if (!wcscmp(mode, L"--cat")) {
            s.selected = PhotoProfile;
            s.scene = Vertical;
        } else if (!wcscmp(mode, L"--compact")) {
            s.selected = FrogProfile;
            ui.zoom = .83f;
            ui.dpi = 120;
        } else if (wcscmp(mode, L"--light"))
            return 2;
        ui.sync();
        ui.zoom *= 1.5f;
        ui.dpi = MulDiv(ui.dpi, 3, 2);
        auto b = paint(ui);
        Bytes bytes;
        return b && pngBytes(*b, bytes) && writeStdout(bytes.data(), (DWORD)bytes.size()) ? 0 : 1;
    }
    report("ZhuaZhua Cursor 2.1 / offline / native x64\n");
    int count = 0;
    for (int p = 0; p < ArtworkCount; p++)
        for (int r = 0; r < PoseCount; r++) {
            auto* a = ui.db.fetch(p, r);
            CHECK(a && a->image);
            for (int side : {12, 25, 38, 100, 200}) {
                HCURSOR h = makeHandle(*a, side);
                if (!h || !checkHandle(h, *a, side)) {
                    char detail[128];
                    snprintf(detail, sizeof(detail), "pose=%d role=%d size=%d error=%lu\n", p, r, side,
                             GetLastError());
                    report(detail);
                }
                CHECK(h && checkHandle(h, *a, side));
                DestroyCursor(h);
                count++;
            }
        }
    CHECK(count == 2080);
    report("PASS 52 poses x 8 roles x 5 sizes = 2080 private HCURSOR, dimensions and hotspots\n");
    CHECK(s.plan().size(Text) == 20 && s.plan().size(Arrow) == 25);
    CHECK(pixels(25, 144) == 38 && pixels(100, 384) == 256);
    CHECK(ui.db.fetch(Pair, Arrow)->x == 500 && ui.db.fetch(Pair, Arrow)->y == 500);
    FakeDesktop sink;
    Session<FakeDesktop> session(sink);
    for (int b = 0; b < ProfileCount; b++) {
        s.selected = b;
        CHECK(session.apply(ui.db, s, 144) && session.active && sink.armed);
        for (int r = 0; r < PoseCount; r++) CHECK(family(preset(b, r), -1) == b);
    }
    CHECK(sink.calls == 54 && sink.reloads == 0);
    s.choice().pose = SystemShape;
    CHECK(session.apply(ui.db, s, 144));
    CHECK(sink.reloads == 1 && sink.calls == 62);
    sink.failAt = sink.calls + 4;
    CHECK(!session.apply(ui.db, s, 144) && !session.active && !sink.armed && sink.reloads == 2);
    s.plan().reset(s.selected);
    CHECK(session.apply(ui.db, s, 96) && session.restore() && session.restore());
    CHECK(!session.active && !sink.armed && sink.reloads == 3);
    report("PASS six presets, nine slots, restore, remap and failure rollback (fake desktop)\n");
    CHECK(example(ui));
    CHECK(s.collection.meta.name == L"桃桃" && s.collection.art[Finger].y == 2100);
    auto corrupt = s.collection.json;
    corrupt.push_back(0x7f);
    Character scratch;
    CHECK(!Reader{}.parse(corrupt.data(), (int)corrupt.size(), scratch));
    s.selected = custom;
    CHECK(session.apply(ui.db, s, 96) && session.restore());
    s.imports[custom][Arrow] = s.collection.art[Text];
    s.choice() = {Imported, 64};
    Bytes data = s.serialize();
    Settings copy;
    CHECK(copy.parse(data) && copy.serialize() == data);
    CHECK(copy.choice().size == 64 && copy.imports[custom][Arrow].x == 2200);
    data.pop_back();
    Settings damaged;
    CHECK(!damaged.parse(data));
    CHECK(!decode(data.data(), data.size()));
    report("PASS workshop JSON, eight in-memory PNGs, custom tips, settings round-trip and invalid input\n");
    for (int b = 0; b < banks; b++) {
        s.selected = b;
        ui.sync();
        ui.dark = b % 2;
        ui.zoom = ui.dark ? 1.25f : 1.f;
        auto bitmap = paint(ui);
        CHECK(bitmap && bitmap->GetWidth() == (UINT)ceilf(W * ui.zoom));
        CHECK(ui.at(255 + 100 * b, 88) == PickBank + b && ui.at(37, 184) == PickRole + Arrow);
        CHECK(ui.at(404, 242) == Try && ui.at(400, 348) == Scale);
        CHECK(ui.at(299, 473) == PickTile + preset(b, Arrow));
        CHECK(ui.at(45, 94) == Toggle && ui.at(154, 649) == Tray);
    }
    ui.editing = true;
    ui.draft = s.collection.art[Finger];
    auto frame = paint(ui);
    CHECK(frame && ui.at(252, 230) == PickTip && ui.at(33, 96) == None);
    ui.setTip(-10, 5000);
    CHECK(ui.draft.x == 0 && ui.draft.y == 9950);
    ui.slide(-10);
    CHECK(ui.current() == MinPoints);
    ui.slide(9000);
    CHECK(ui.current() == MaxPoints);
    report("PASS offscreen light/dark rendering, hit testing, scale and hotspot editor\n");
    report("SELFTEST OK | 0 system cursor writes | 0 settings files | 0 desktop windows\n");
    return 0;
}
#undef CHECK
