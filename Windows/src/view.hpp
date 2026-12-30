#pragma once
#include "session.hpp"
constexpr int W = 952, H = 676;
enum Control {
    None = 0,
    Toggle,
    Reset,
    Tray,
    LoadPack,
    Try,
    Small,
    Scale,
    Large,
    Separate,
    Family,
    Original,
    LoadSingle,
    Reuse,
    EditTip,
    PickTip,
    CancelTip,
    SaveTip,
    About,
    PickBank = 50,
    PickRole = 60,
    PickTile = 100
};
constexpr float slideStart = 342.f, slideEnd = 682.f;
struct Hit {
    int id;
    RectF rect;
};
struct UI {
    Settings prefs;
    Catalog db;
    int browse = PairProfile, hot = 0, focus = 0, drag = 0;
    bool enabled = true, dark = false, editing = false;
    UINT dpi = 96;
    float zoom = 1;
    Graphic draft;
    vector<Hit> hits;
    void sync() { browse = family(prefs.choice().pose, prefs.selected); }
    int at(float x, float y) const {
        for (auto& h : hits)
            if (h.rect.Contains(x, y)) return h.id;
        return 0;
    }
    RectF rect(int id) const {
        for (auto& h : hits)
            if (h.id == id) return h.rect;
        return {};
    }
    void adjust(int v) {
        v = std::clamp(v, int(MinPoints), int(MaxPoints));
        if (prefs.choice().size)
            prefs.choice().size = (BYTE)v;
        else
            prefs.plan().base = (BYTE)v;
    }
    int current() { return prefs.choice().size ? prefs.choice().size : prefs.plan().base; }
    void slide(float x) {
        adjust((int)lround(MinPoints + (x - slideStart) * (MaxPoints - MinPoints) / (slideEnd - slideStart)));
    }
    void setTip(float x, float y) {
        auto box = rect(PickTip);
        if (box.Width > 0 && box.Height > 0) {
            draft.x = std::clamp((int)floor((x - box.X) * 200 / box.Width), 0, 199) * 50;
            draft.y = std::clamp((int)floor((y - box.Y) * 200 / box.Height), 0, 199) * 50;
        }
    }
};
using Ink = unsigned;
static Color tone(Ink rgb) {
    return Color(255, (rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255);
}
struct Painter {
    Graphics& g;
    UI& u;
    Settings& s;
    Ink paper, panel, card, ink, dim, sub, edge, accent, tint, hover, solid, track;
    Painter(Graphics& graph, UI& model) : g(graph), u(model), s(u.prefs) {
        paper = c(0xfdfdfd, 0x1b1d21);
        panel = c(0xf2f5f6, 0x202329);
        card = c(0xffffff, 0x272b31);
        ink = c(0x182a2f, 0xf6f7fa);
        dim = c(0x4f636b, 0xc0ccd4);
        sub = c(0x63767d, 0xa2b2bc);
        edge = c(0xe0e7e8, 0x393f47);
        accent = c(0x00746a, 0x69dbca);
        tint = c(0xdff3ee, 0x143f3c);
        hover = c(0xeaf1f2, 0x303a40);
        solid = c(0x00796e, 0x087c70);
        track = c(0xd3dfe1, 0x434f57);
    }
    Ink c(Ink day, Ink night) const { return u.dark ? night : day; }
    void box(float x, float y, float w, float h, float r, Ink bg, Ink stroke = 0, float width = 1) {
        GraphicsPath path;
        if (r > 0) {
            float d = 2 * r;
            path.AddArc(x, y, d, d, 180, 90);
            path.AddArc(x + w - d, y, d, d, 270, 90);
            path.AddArc(x + w - d, y + h - d, d, d, 0, 90);
            path.AddArc(x, y + h - d, d, d, 90, 90);
            path.CloseFigure();
        } else
            path.AddRectangle(RectF(x, y, w, h));
        if (bg) {
            SolidBrush brush(tone(bg));
            g.FillPath(&brush, &path);
        }
        if (stroke) {
            Pen pen(tone(stroke), width);
            g.DrawPath(&pen, &path);
        }
    }
    void line(float x, float y, float x2, float y2, Ink color, float width = 1) {
        Pen p(tone(color), width);
        p.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
        g.DrawLine(&p, x, y, x2, y2);
    }
    void dot(float x, float y, float r, Ink color) {
        SolidBrush brush(tone(color));
        g.FillEllipse(&brush, x - r, y - r, r * 2, r * 2);
    }
    void txt(const wstring& str, float x, float cy, float w, float size, Ink color, bool bold = false,
             int align = 0, const wchar_t* font = L"Microsoft YaHei UI") {
        Font f(font, size, bold ? FontStyleBold : FontStyleRegular, UnitPixel);
        SolidBrush brush(tone(color));
        StringFormat fmt;
        fmt.SetFormatFlags(StringFormatFlagsNoWrap);
        fmt.SetAlignment((StringAlignment)align);
        fmt.SetLineAlignment(StringAlignmentCenter);
        fmt.SetTrimming(StringTrimmingEllipsisCharacter);
        RectF bounds(x, cy - size * 1.1f, w, size * 2.2f);
        g.DrawString(str.c_str(), -1, &f, bounds, &fmt, &brush);
    }
    void art(Graphic* a, float cx, float cy, float side) {
        if (a && a->image) {
            float x = roundf((cx - side / 2) * u.zoom) / u.zoom;
            float y = roundf((cy - side / 2) * u.zoom) / u.zoom;
            g.DrawImage(a->image.get(), RectF(x, y, side, side));
        } else {
            glyph(L"\uE7C9", cx, cy, std::min(side * .64f, 48.f), dim);
        }
    }
    void glyph(const wstring& mark, float x, float cy, float size, Ink color) {
        txt(mark, x - size, cy, 2 * size, size, color, false, 1, L"Segoe MDL2 Assets");
    }
    void check(float x, float y) {
        dot(x, y, 8, solid);
        line(x - 3.6f, y, x - 1, y + 2.5f, 0xffffff, 1.55f);
        line(x - 1, y + 2.5f, x + 3.6f, y - 2.4f, 0xffffff, 1.55f);
    }
    bool hit(int id, float x, float y, float w, float h) {
        u.hits.push_back({id, RectF(x, y, w, h)});
        return id == u.hot;
    }
    void focus() {
        if (!u.focus) return;
        RectF r = u.rect(u.focus);
        if (r.Width <= 0) return;
        box(r.X - 2, r.Y - 2, r.Width + 4, r.Height + 4, 8, 0, accent, 1.5f);
    }
    void button(int id, float x, float y, float w, const wstring& title, bool primary = false,
                bool chosen = false, bool menu = false) {
        bool hi = hit(id, x, y, w, 32);
        box(x, y, w, 32, 7,
            primary  ? (hi ? 0x00685e : solid)
            : hi     ? hover
            : chosen ? tint
                     : card,
            primary  ? 0
            : chosen ? accent
                     : edge);
        txt(title, x + 3, y + 15.5f, w - (menu ? 24 : 6), 13,
            primary  ? 0xffffff
            : chosen ? accent
                     : ink,
            primary, 1);
        if (menu) glyph(L"\uE70D", x + w - 16, y + 16, 10, dim);
    }
    void toggle(float x, float y, bool on) {
        box(x, y, 37, 21, 10.5f, on ? solid : sub);
        dot(x + (on ? 26.5f : 10.5f), y + 10.5f, 7.6f, 0xffffff);
    }
    void sidebar() {
        box(0, 0, 208, H, 0, panel);
        line(208, 0, 208, H, edge);
        box(19, 22, 34, 34, 10, solid);
        dot(36, 43, 6.5f, 0xffffff);
        dot(27, 37, 2.65f, 0xffffff);
        dot(33, 32.5, 2.65f, 0xffffff);
        dot(40, 32.5, 2.65f, 0xffffff);
        dot(45.5, 37.5, 2.65f, 0xffffff);
        txt(AppName, 62, 39, 130, 20, ink, true);
        bool hi = hit(Toggle, 14, 75, 180, 46);
        box(14, 75, 180, 46, 10, hi ? hover : card, edge);
        txt(u.enabled ? L"光标已启用" : L"光标已暂停", 25, 98, 112, 14, ink, true);
        toggle(145, 87.5f, u.enabled);
        txt(L"常用场景", 22, 149, 160, 12, sub, true);
        txt(L"调整窗口", 22, 357, 160, 12, sub, true);
        for (int i = 0; i < PoseCount; i++) {
            int r = order[i], p = s.plan().data[r].pose;
            float y = 168 + 42 * i + (i >= 4 ? 40 : 0);
            bool chosen = s.scene == r, over = hit(PickRole + r, 12, y, 184, 39);
            if (chosen || over) box(12, y, 184, 39, 8, chosen ? tint : hover);
            if (chosen) box(12, y + 10, 3.5f, 19, 1.75f, accent);
            art(s.graphic(u.db, p, r), 39, y + 19.5f, 29);
            txt(scenes[r], 63, y + 19.5f, 124, 14, chosen ? accent : ink, chosen);
        }
        line(21, 564, 187, 564, edge);
        for (int i = 0; i < 2; i++) {
            float y = 578 + i * 40;
            if (hit(i ? Tray : Reset, 13, y, 182, 36)) box(13, y, 182, 36, 8, hover);
            glyph(i ? L"\uE74A" : L"\uE777", 36, y + 18, 15, dim);
            txt(i ? L"收起到托盘" : L"恢复默认设置", 55, y + 18, 132, 13, dim);
        }
    }
    void series() {
        txt(L"光标系列", 234, 33, 175, 21, ink, true);
        if (s.collection.valid()) {
            if (s.selected == custom) txt(s.collection.meta.credit, 375, 34, 440, 12, sub, false, 2);
            button(LoadPack, 825, 17, 100, L"更换导入");
        } else
            txt(L"选择系列后，八个场景一起切换", 472, 34, 454, 13, sub, false, 2);
        for (int b = 0; b < banks; b++) {
            float x = 235 + b * 100;
            bool add = b == custom && !s.collection.valid();
            bool over = hit(add ? LoadPack : PickBank + b, x, 64, 90, 89), sel = s.selected == b;
            box(x, 64, 90, 89, 12, sel ? tint : over ? hover : card, sel ? accent : edge, sel ? 1.65f : 1);
            if (add) {
                line(x + 36, 95, x + 54, 95, accent, 2.2f);
                line(x + 45, 86, x + 45, 104, accent, 2.2f);
            } else
                art(s.graphic(u.db, preset(b, Arrow), Arrow), x + 45, 95, 49);
            txt(s.profileName(b), x + 4, 134, 82, 13, sel || add ? accent : ink, sel, 1);
            if (sel) check(x + 76, 78);
        }
    }
    void preview() {
        auto& p = s.plan();
        int r = s.scene, pose = s.choice().pose;
        Graphic* a = s.graphic(u.db, pose, r);
        Ink bg = c(0xeaf7f4, 0x192f30), dots = c(0xcce7e1, 0x254548);
        bool over = hit(Try, 235, 169, 690, 135);
        box(235, 169, 690, 135, 15, bg, over ? accent : 0);
        for (int i = 0; i < 10; i++)
            for (int j = 0; j < 7; j++) dot(250 + i * 16, 188 + j * 16, 1.45f, dots);
        art(a, 322, 236.5f, 121);
        wstring tag =
            pose == Imported || pose == SystemShape ? scenes[r] : s.profileName(family(pose, s.selected));
        txt(tag, 422, 200, 293, 13, accent, true);
        txt(s.title(pose), 421, 234, 303, 23, ink, true);
        txt(!a           ? L"此场景保留 Windows 光标"
            : !u.enabled ? L"启用后可在这里试用"
            : over       ? L"当前正在试用这个造型"
                         : L"把鼠标移到这里试用",
            421, 271, 315, 13, dim);
        line(746, 192, 746, 281, c(0xcce5e0, 0x365657));
        int n = pixels(p.size(r), u.dpi);
        if (a) {
            float side = std::min(86.f, n / u.zoom);
            art(a, 835, 224, side);
            wstring caption = wstring(n / u.zoom > 87 ? L"缩略预览  " : L"实际大小  ") + number(n) + L" px";
            if (u.dpi != 96) caption += L"  ·  " + number(MulDiv(u.dpi, 100, 96)) + L"%";
            txt(caption, 749, 281, 172, 12, dim, false, 1);
        } else
            txt(L"系统原样", 755, 236, 160, 14, dim, false, 1);
    }
    void sizeBar() {
        float y = 344;
        int v = u.current();
        txt(s.choice().size ? L"单独大小" : L"系列大小", 234, y, 75, 14, ink, true);
        for (int i = 0; i < 2; i++) {
            float x = i ? 704 : 320;
            if (hit(i ? Large : Small, x - 14, y - 14, 28, 28)) box(x - 14, y - 14, 28, 28, 7, hover);
            line(x - 5, y, x + 5, y, dim, 1.7f);
            if (i) line(x, y - 5, x, y + 5, dim, 1.7f);
        }
        hit(Scale, slideStart - 7, y - 14, slideEnd - slideStart + 14, 28);
        float x = slideStart + (v - MinPoints) * (slideEnd - slideStart) / (MaxPoints - MinPoints);
        line(slideStart, y, slideEnd, y, track, 4.2f);
        line(slideStart, y, x, y, solid, 4.2f);
        dot(x, y, 10, track);
        dot(x, y, 9, card);
        dot(x, y, u.hot == Scale ? 7 : 5.6f, solid);
        txt(number(v), 720, y, 43, 15, ink, true, 1);
        bool over = hit(Separate, 773, y - 16, 152, 32);
        if (over) box(773, y - 16, 152, 32, 7, hover);
        if (s.choice().size)
            check(794, y);
        else
            box(786, y - 8, 16, 16, 4, card, sub);
        txt(L"仅调当前场景", 808, y, 116, 13, dim);
    }
    void poses() {
        line(235, 380, 925, 380, edge);
        int r = s.scene, p = s.choice().pose, b = u.browse;
        txt(scenes[r], 234, 410, 184, 18, ink, true);
        button(Family, 459, 395, 129, s.profileName(b), false, false, true);
        button(Original, 598, 395, 94, L"系统原样", false, p == SystemShape);
        if (s.imports[s.selected][r].image) {
            if (p == Imported)
                button(EditTip, 702, 395, 106, L"校准点击点");
            else
                button(Reuse, 702, 395, 106, L"上次导入");
        }
        button(LoadSingle, 818, 395, 107, L"导入图片…");
        int cols = b == PhotoProfile || b == ToonProfile ? 5 : 4;
        float w = (690.f - 10 * (cols - 1)) / cols;
        for (int i = 0; i < cols * 2; i++) {
            int tile = i < 8 ? preset(b, order[i]) : preset(b, i);
            float x = 235 + (i % cols) * (w + 10), y = 440 + (i / cols) * 91;
            bool over = hit(PickTile + tile, x, y, w, 82), sel = tile == p;
            box(x, y, w, 82, 10, sel ? tint : over ? hover : card, sel ? accent : edge, sel ? 1.6f : 1.f);
            art(s.graphic(u.db, tile, r), x + w / 2, y + 29, 49);
            txt(s.title(tile), x + 5, y + 65, w - 10, 13, sel ? accent : dim, sel, 1);
            if (sel) check(x + w - 15, y + 15);
        }
        line(235, 631, 925, 631, edge);
        txt(L"双鼠原作 @美叽和大鼠（砂糖仙贝）  ·  小奶蛙参考 @汤圆（小红书）  ·  禁止商用", 234, 652, 612, 12,
            dim);
        if (hit(About, 850, 634, 77, 35)) box(850, 636, 77, 30, 6, hover);
        txt(L"关于与署名", 844, 652, 85, 12, accent, true, 2);
    }
    void editor() {
        SolidBrush shadow(Color(120, 6, 18, 23));
        g.FillRectangle(&shadow, 0, 0, W, H);
        u.hits.clear();
        box(204, 106, 544, 464, 18, card, edge);
        txt(L"校准点击位置", 233, 145, 350, 20, ink, true);
        txt(L"拖动准星到箭头尖或接触点，方向键可以微调。", 233, 178, 492, 14, dim);
        float x = 233, y = 207;
        hit(PickTip, x, y, 272, 272);
        for (int j = 0; j < 16; j++)
            for (int i = 0; i < 16; i++) box(x + i * 17, y + j * 17, 17, 17, 0, (i + j) % 2 ? edge : panel);
        art(&u.draft, x + 136, y + 136, 272);
        float px = x + u.draft.x * .0272f, py = y + u.draft.y * .0272f;
        Ink red = 0xe54639;
        line(px, y, px, y + 272, red, 1.3f);
        line(x, py, x + 272, py, red, 1.3f);
        dot(px, py, 5, red);
        dot(px, py, 2.6, 0xffffff);
        txt(scenes[s.scene], 526, 241, 198, 17, ink, true, 1);
        art(&u.draft, 624, 319, 74);
        txt(L"X  " + number(u.draft.x / 50) + L"      Y  " + number(u.draft.y / 50), 526, 391, 198, 16, accent,
            true, 1);
        txt(L"左上角为原点 · 200 格", 526, 427, 198, 13, dim, false, 1);
        button(CancelTip, 486, 510, 101, L"取消");
        button(SaveTip, 599, 510, 120, L"使用图片", true);
    }
    void draw() {
        quality(g);
        g.Clear(tone(paper));
        g.ScaleTransform(u.zoom, u.zoom);
        u.hits.clear();
        sidebar();
        series();
        preview();
        sizeBar();
        poses();
        if (u.editing) editor();
        focus();
    }
};
static ImagePtr paint(UI& ui) {
    ImagePtr bmp(new Bitmap(int(ceilf(W * ui.zoom)), int(ceilf(H * ui.zoom)), PixelFormat32bppPARGB));
    Graphics g(bmp.get());
    Painter(g, ui).draw();
    return bmp;
}
