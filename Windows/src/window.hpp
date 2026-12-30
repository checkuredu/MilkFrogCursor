#pragma once
#include "view.hpp"

static constexpr UINT TrayEvent = WM_APP + 7;
static constexpr UINT SaveTimer = 101, GuardTimer = 102;
static constexpr UINT desktopStyle = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
static bool themeDark() {
    DWORD light = 1, size = sizeof(light);
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                 L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &light, &size);
    return light == 0;
}
static HICON appIcon(int n) {
    return (HICON)LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(101), IMAGE_ICON, n, n, LR_SHARED);
}
static wstring pickFile(HWND owner, bool pack) {
    wchar_t path[32768] = {};
    OPENFILENAMEW dlg{sizeof(dlg)};
    dlg.hwndOwner = owner;
    dlg.lpstrFile = path;
    dlg.nMaxFile = 32768;
    dlg.lpstrFilter = pack ? L"角色清单 (character.json)\0character.json\0\0" : L"光标图片 (*.png)\0*.png\0\0";
    dlg.lpstrTitle = pack ? L"选择解压后的 character.json" : L"选择 PNG 光标图片";
    dlg.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_DONTADDTORECENT;
    return GetOpenFileNameW(&dlg) ? path : L"";
}
static wstring menuLabel(wstring txt) {
    size_t k = 0;
    while ((k = txt.find('&', k)) != wstring::npos) {
        txt.insert(k, L"&");
        k += 2;
    }
    return txt;
}

struct Window {
    HWND hwnd = nullptr;
    UI ui;
    Settings& s = ui.prefs;
    Desktop desktop;
    Session<Desktop> session{desktop};
    HCURSOR sample = nullptr;
    NOTIFYICONDATAW tray{sizeof(tray)};
    UINT shellRestart = RegisterWindowMessageW(L"TaskbarCreated");
    bool inTray = false, dirty = false, saveFailed = false, tracking = false, closing = false,
         guardReady = false;
    int pressed = 0;
    ImagePtr buffer;
    void refresh() {
        buffer.reset();
        InvalidateRect(hwnd, nullptr, FALSE);
    }
    void message(const wstring& text, UINT type = MB_ICONINFORMATION) {
        MessageBoxW(hwnd, text.c_str(), AppName, MB_OK | type);
    }
    bool confirm(const wstring& text) {
        return MessageBoxW(hwnd, text.c_str(), AppName, MB_OKCANCEL | MB_ICONQUESTION | MB_DEFBUTTON2) == IDOK;
    }
    void resetPreview() {
        if (sample) {
            if (GetCursor() == sample) SetCursor(LoadCursorW(nullptr, IDC_ARROW));
            DestroyCursor(sample);
            sample = nullptr;
        }
    }
    void trayIcon(bool add = false) {
        tray.hWnd = hwnd;
        tray.uID = 1;
        tray.uFlags = NIF_ICON | NIF_TIP | NIF_MESSAGE;
        tray.hIcon = appIcon(16);
        tray.uCallbackMessage = TrayEvent;
        wstring tip = wstring(AppName) + L" · " + (ui.enabled ? s.profileName(s.selected) : L"已暂停");
        wcsncpy_s(tray.szTip, tip.c_str(), _TRUNCATE);
        if (add || !inTray)
            inTray = Shell_NotifyIconW(NIM_ADD, &tray) != FALSE;
        else if (!Shell_NotifyIconW(NIM_MODIFY, &tray))
            inTray = Shell_NotifyIconW(NIM_ADD, &tray) != FALSE;
    }
    void show() {
        ShowWindow(hwnd, IsIconic(hwnd) ? SW_RESTORE : SW_SHOW);
        SetForegroundWindow(hwnd);
        refresh();
    }
    void remember() {
        dirty = true;
        SetTimer(hwnd, SaveTimer, 350, nullptr);
    }
    void save() {
        KillTimer(hwnd, SaveTimer);
        if (!dirty) return;
        if (saveSettings(s)) {
            dirty = false;
            saveFailed = false;
        } else if (!saveFailed && !closing) {
            saveFailed = true;
            message(L"无法保存到本机用户目录。本次调整仍可预览，重新打开可能丢失。", MB_ICONWARNING);
        }
    }
    void apply(bool persist = true) {
        if (closing) return;
        resetPreview();
        if (persist) remember();
        if (ui.enabled && !guardReady) guardReady = desktop.start();
        bool ok = ui.enabled ? (guardReady && session.apply(ui.db, s, ui.dpi)) : session.restore();
        if (!ok) {
            ui.enabled = false;
            bool restored = session.restore();
            if (!IsWindowVisible(hwnd)) show();
            message(restored ? L"未能启用自定义光标。已暂停应用，可以继续设计和预览。"
                             : L"Windows 没有成功恢复指针。请打开鼠标属性，在「指针」页重新应用原方案。",
                    MB_ICONWARNING);
        }
        trayIcon();
        refresh();
    }
    void changeBank(int b) {
        if (b < 0 || b >= banks || (b == custom && !s.collection.valid())) return;
        s.selected = b;
        ui.browse = b;
        apply();
    }
    void role(int r) {
        s.scene = r;
        ui.sync();
        resetPreview();
        remember();
        refresh();
    }
    void setPose(int p) {
        s.choice().pose = (BYTE)p;
        apply();
    }
    void pack() {
        wstring path = pickFile(hwnd, true);
        if (path.empty()) return;
        Collection temp;
        wstring error;
        if (!temp.read(path, error)) {
            message(error, MB_ICONWARNING);
            return;
        }
        if (s.collection.valid() && !confirm(L"用「" + temp.meta.name + L"」替换「" + s.collection.meta.name +
                                             L"」？引用旧系列的场景也会换成新图。原始文件会保留。"))
            return;
        s.collection = std::move(temp);
        s.plans[custom].reset(custom);
        for (auto& image : s.imports[custom]) image = {};
        changeBank(custom);
    }
    void edit(bool old) {
        Graphic img;
        if (old)
            img = s.imports[s.selected][s.scene];
        else {
            wstring path = pickFile(hwnd, false);
            if (path.empty()) return;
            Bytes bytes;
            if (!readBytes(path, bytes, 16 * 1024 * 1024) || !img.load(bytes, false)) {
                message(L"请使用有效的 PNG，宽高各不超过 4096 像素，文件不超过 16 MB。", MB_ICONWARNING);
                return;
            }
            if (auto* a = s.graphic(ui.db, s.choice().pose, s.scene)) {
                img.x = a->x / 50 * 50;
                img.y = a->y / 50 * 50;
            }
        }
        ui.draft = std::move(img);
        ui.editing = true;
        ui.focus = PickTip;
        ui.hot = 0;
        refresh();
        UpdateWindow(hwnd);
    }
    void finishEditor(bool use) {
        if (use) s.imports[s.selected][s.scene] = std::move(ui.draft);
        ui.draft = {};
        ui.editing = false;
        ui.focus = 0;
        ui.hot = 0;
        if (use)
            setPose(Imported);
        else
            refresh();
    }
    void chooseFamily() {
        HMENU menu = CreatePopupMenu();
        for (int b = 0; b < banks; b++)
            if (b != custom || s.collection.valid())
                AppendMenuW(menu, MF_STRING | (b == ui.browse ? MF_CHECKED : 0), b + 1,
                            menuLabel(s.profileName(b)).c_str());
        auto rect = ui.rect(Family);
        POINT pt{(LONG)(rect.X * ui.zoom), (LONG)((rect.Y + rect.Height) * ui.zoom)};
        ClientToScreen(hwnd, &pt);
        int choice =
            TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTALIGN, pt.x, pt.y, 0, hwnd, nullptr);
        DestroyMenu(menu);
        if (choice) {
            ui.browse = choice - 1;
            ui.focus = 0;
            refresh();
        }
    }
    void trayMenu() {
        if (ui.editing) {
            show();
            return;
        }
        HMENU menu = CreatePopupMenu();
        AppendMenuW(menu, MF_STRING, 1, L"打开爪爪光标");
        SetMenuDefaultItem(menu, 1, FALSE);
        AppendMenuW(menu, MF_STRING, 2, ui.enabled ? L"暂停并恢复系统光标" : L"启用光标");
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        for (int b = 0; b < banks; b++)
            if (b != custom || s.collection.valid())
                AppendMenuW(menu, MF_STRING | (s.selected == b ? MF_CHECKED : 0), 10 + b,
                            menuLabel(s.profileName(b)).c_str());
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING, 3, L"退出并恢复系统光标");
        POINT pt{};
        GetCursorPos(&pt);
        SetForegroundWindow(hwnd);
        int item = TrackPopupMenu(
            menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTALIGN | TPM_BOTTOMALIGN | TPM_RIGHTBUTTON, pt.x, pt.y,
            0, hwnd, nullptr);
        DestroyMenu(menu);
        PostMessageW(hwnd, WM_NULL, 0, 0);
        if (item == 1) show();
        if (item == 2) act(Toggle);
        if (item == 3) PostMessageW(hwnd, WM_CLOSE, 0, 0);
        if (item >= 10) changeBank(item - 10);
    }
    void act(int id) {
        if (ui.editing) {
            if (id == SaveTip || id == CancelTip) finishEditor(id == SaveTip);
            return;
        }
        if (id >= PickTile) {
            setPose(id - PickTile);
            return;
        }
        if (id >= PickRole) {
            role(id - PickRole);
            return;
        }
        if (id >= PickBank) {
            changeBank(id - PickBank);
            return;
        }
        switch (id) {
        case Toggle:
            ui.enabled = !ui.enabled;
            apply(false);
            break;
        case Reset: {
            HMENU m = CreatePopupMenu();
            AppendMenuW(m, MF_STRING, 1, (L"仅恢复「" + wstring(scenes[s.scene]) + L"」").c_str());
            AppendMenuW(m, MF_STRING, 2,
                        (L"重置「" + menuLabel(s.profileName(s.selected)) + L"」整个系列…").c_str());
            auto box = ui.rect(Reset);
            POINT point{(LONG)(box.X * ui.zoom), (LONG)(box.Y * ui.zoom)};
            ClientToScreen(hwnd, &point);
            int result = TrackPopupMenu(m, TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTALIGN | TPM_BOTTOMALIGN,
                                        point.x, point.y, 0, hwnd, nullptr);
            DestroyMenu(m);
            if (result == 1) {
                s.choice() = {(BYTE)preset(s.selected, s.scene), 0};
                ui.browse = s.selected;
                apply();
            }
            if (result == 2 && confirm(L"恢复「" + s.profileName(s.selected) +
                                       L"」的默认造型和大小？上次导入的图片仍会保留。")) {
                s.plan().reset(s.selected);
                ui.browse = s.selected;
                apply();
            }
            break;
        }
        case Tray:
            trayIcon();
            if (inTray) {
                ShowWindow(hwnd, SW_HIDE);
                buffer.reset();
            } else
                message(L"系统托盘暂时不可用，请使用最小化。");
            break;
        case LoadPack:
            pack();
            break;
        case Small:
        case Large:
            ui.adjust(ui.current() + (id == Large ? 1 : -1));
            apply();
            break;
        case Separate:
            s.choice().size = s.choice().size ? 0 : (BYTE)s.plan().size(s.scene);
            apply();
            break;
        case Family:
            chooseFamily();
            break;
        case Original:
            setPose(SystemShape);
            break;
        case LoadSingle:
            edit(false);
            break;
        case Reuse:
            setPose(Imported);
            break;
        case EditTip:
            edit(true);
            break;
        case About: {
            wstring msg =
                L"爪爪光标 · Windows 预览版 2.1.0\n\n双鼠角色与表情原作 "
                L"@美叽和大鼠（砂糖仙贝）\n小奶蛙造型参考 "
                L"@汤圆（小红书）\n黏糕根据主人提供的照片设计\n仅供非商业使用，详细来源见 CREDITS.md。";
            if (s.collection.valid())
                msg += L"\n\n" + s.collection.meta.name + L" · " + s.collection.meta.credit;
            message(msg + L"\n\nCtrl + 1–8 选择场景，Tab "
                          L"切换控件，方向键调节大小。\n关闭窗口或从托盘退出将恢复 Windows 保存的指针方案。");
            break;
        }
        }
    }
    void key(int vk) {
        if (vk == VK_TAB) {
            if (ui.hits.empty()) return;
            bool rev = GetKeyState(VK_SHIFT) < 0;
            int n = (int)ui.hits.size();
            int i = 0;
            while (i < n && ui.hits[i].id != ui.focus) i++;
            if (i == n) i = rev ? 0 : n - 1;
            ui.focus = ui.hits[(i + (rev ? -1 : 1) + n) % n].id;
            refresh();
            return;
        }
        if (vk == VK_ESCAPE) {
            if (ui.editing)
                finishEditor(false);
            else {
                ui.focus = 0;
                refresh();
            }
            return;
        }
        if (vk == VK_SPACE || vk == VK_RETURN) {
            act(ui.focus == PickTip && vk == VK_RETURN ? SaveTip : ui.focus);
            return;
        }
        int dx = (vk == VK_RIGHT) - (vk == VK_LEFT), dy = (vk == VK_DOWN) - (vk == VK_UP);
        if (ui.editing) {
            if (dx || dy) {
                ui.draft.x = std::clamp(ui.draft.x + dx * 50, 0, 9950);
                ui.draft.y = std::clamp(ui.draft.y + dy * 50, 0, 9950);
                refresh();
            }
        } else if (GetKeyState(VK_CONTROL) < 0 && vk >= '1' && vk <= '8')
            role(order[vk - '1']);
        else if (dx || dy)
            act(dx - dy > 0 ? Large : Small);
    }
    void hover(int id) {
        if (ui.hot != id) {
            ui.hot = id;
            refresh();
        }
    }
    void dragging(float x, float y) {
        if (ui.drag == Scale) {
            ui.slide(x);
            resetPreview();
        } else if (ui.drag == PickTip)
            ui.setTip(x, y);
        refresh();
    }
    void release() {
        int drag = ui.drag;
        ui.drag = 0;
        pressed = 0;
        if (GetCapture() == hwnd) ReleaseCapture();
        if (drag == Scale) apply();
    }
    bool localCursor() {
        if (!IsWindowVisible(hwnd) || ui.drag == Scale) return false;
        POINT pt;
        GetCursorPos(&pt);
        ScreenToClient(hwnd, &pt);
        int id = ui.at(pt.x / ui.zoom, pt.y / ui.zoom);
        if (id == PickTip || ui.drag == PickTip) {
            SetCursor(LoadCursorW(nullptr, IDC_CROSS));
            return true;
        }
        if (id != Try || !ui.enabled) return false;
        if (!sample) {
            Graphic* a = s.graphic(ui.db, s.choice().pose, s.scene);
            if (!a) return false;
            sample = makeHandle(*a, pixels(s.plan().size(s.scene), ui.dpi));
        }
        if (sample) SetCursor(sample);
        return sample != nullptr;
    }
    void theme() {
        ui.dark = themeDark();
        BOOL dark = ui.dark;
        DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));
        refresh();
    }
    void fit(UINT dpi, RECT area, int x, int y, bool center) {
        ui.dpi = dpi;
        resetPreview();
        RECT rect{};
        AdjustWindowRectExForDpi(&rect, desktopStyle, FALSE, 0, dpi);
        int borderW = rect.right - rect.left, borderH = rect.bottom - rect.top;
        int sw = area.right - area.left, sh = area.bottom - area.top;
        ui.zoom = std::max(
            .35f, std::min({dpi / 96.f, (sw - borderW - 16) / float(W), (sh - borderH - 16) / float(H)}));
        int w = (int)ceilf(W * ui.zoom) + borderW, h = (int)ceilf(H * ui.zoom) + borderH;
        x = center ? area.left + (sw - w) / 2
                   : std::clamp(x, (int)area.left, (int)std::max(area.left, area.right - w));
        y = center ? area.top + (sh - h) / 2
                   : std::clamp(y, (int)area.top, (int)std::max(area.top, area.bottom - h));
        SetWindowPos(hwnd, nullptr, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
        refresh();
    }
    void shutdown() {
        if (closing) return;
        closing = true;
        KillTimer(hwnd, GuardTimer);
        save();
        resetPreview();
        if (inTray) Shell_NotifyIconW(NIM_DELETE, &tray);
        session.restore();
    }
    LRESULT handle(UINT msg, WPARAM wp, LPARAM lp) {
        float x = GET_X_LPARAM(lp) / ui.zoom, y = GET_Y_LPARAM(lp) / ui.zoom;
        if (msg == shellRestart && msg) {
            trayIcon(true);
            if (!inTray) show();
            return 0;
        }
        switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd, &ps);
            if (!buffer) buffer = paint(ui);
            {
                Graphics screen(dc);
                screen.SetPageUnit(UnitPixel);
                screen.DrawImage(buffer.get(), 0, 0, (int)buffer->GetWidth(), (int)buffer->GetHeight());
            }
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_SETTINGCHANGE:
        case WM_THEMECHANGED:
            theme();
            break;
        case WM_DPICHANGED: {
            RECT next = *(RECT*)lp;
            MONITORINFO mi{sizeof(mi)};
            GetMonitorInfoW(MonitorFromRect(&next, MONITOR_DEFAULTTONEAREST), &mi);
            fit(HIWORD(wp), mi.rcWork, next.left, next.top, false);
            if (guardReady && ui.enabled) apply(false);
            return 0;
        }
        case WM_SETCURSOR:
            if (LOWORD(lp) == HTCLIENT && localCursor()) return TRUE;
            break;
        case WM_MOUSEMOVE:
            if (!tracking) {
                TRACKMOUSEEVENT t{sizeof(t), TME_LEAVE, hwnd, 0};
                tracking = TrackMouseEvent(&t) != FALSE;
            }
            if (ui.drag)
                dragging(x, y);
            else
                hover(ui.at(x, y));
            return 0;
        case WM_MOUSELEAVE:
            tracking = false;
            hover(0);
            return 0;
        case WM_LBUTTONDOWN: {
            int id = ui.at(x, y);
            ui.focus = 0;
            pressed = id;
            if (id) {
                SetCapture(hwnd);
                if (id == Scale || id == PickTip) {
                    ui.drag = id;
                    dragging(x, y);
                }
            }
            refresh();
            return 0;
        }
        case WM_LBUTTONUP: {
            int id = ui.at(x, y);
            bool click = id && id == pressed && !ui.drag;
            if (ui.drag) dragging(x, y);
            release();
            if (click) act(id);
            return 0;
        }
        case WM_CAPTURECHANGED:
        case WM_CANCELMODE:
            if (ui.drag || pressed) release();
            break;
        case WM_KEYDOWN:
            key((int)wp);
            return 0;
        case TrayEvent:
            if (lp == WM_LBUTTONUP || lp == WM_LBUTTONDBLCLK) show();
            if (lp == WM_RBUTTONUP || lp == WM_CONTEXTMENU) trayMenu();
            return 0;
        case WM_TIMER:
            if (wp == SaveTimer) save();
            if (wp == GuardTimer && guardReady && !desktop.alive()) {
                guardReady = false;
                ui.enabled = false;
                apply(false);
                show();
                message(L"恢复进程已停止，已暂停自定义光标。请重新打开应用。", MB_ICONWARNING);
            }
            return 0;
        case WM_CLOSE:
            if (!session.restore() &&
                !confirm(L"恢复系统指针失败，仍要退出吗？可以在 Windows 鼠标属性中重新应用指针方案。"))
                return 0;
            shutdown();
            DestroyWindow(hwnd);
            return 0;
        case WM_QUERYENDSESSION:
            return TRUE;
        case WM_ENDSESSION:
            if (wp) shutdown();
            return 0;
        case WM_DESTROY:
            shutdown();
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    static LRESULT CALLBACK proc(HWND window, UINT msg, WPARAM wp, LPARAM lp) {
        Window* self = (Window*)GetWindowLongPtrW(window, GWLP_USERDATA);
        if (msg == WM_NCCREATE) {
            self = (Window*)((CREATESTRUCTW*)lp)->lpCreateParams;
            self->hwnd = window;
            SetWindowLongPtrW(window, GWLP_USERDATA, (LONG_PTR)self);
        }
        return self ? self->handle(msg, wp, lp) : DefWindowProcW(window, msg, wp, lp);
    }
    int run(HINSTANCE instance) {
        if (!ui.db.open()) return 10;
        wstring dir = settingsPath();
        Bytes data;
        if (!dir.empty() && readBytes(dir + L"\\settings.paw", data, 18 * 1024 * 1024)) {
            Settings loaded;
            if (loaded.parse(data)) s = std::move(loaded);
        }
        ui.sync();
        WNDCLASSEXW cls{sizeof(cls)};
        cls.lpfnWndProc = proc;
        cls.hInstance = instance;
        cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        cls.hIcon = appIcon(32);
        cls.hIconSm = appIcon(16);
        cls.lpszClassName = WinClass;
        if (!RegisterClassExW(&cls)) return 11;
        if (!CreateWindowExW(0, WinClass, AppName, desktopStyle, CW_USEDEFAULT, CW_USEDEFAULT, W, H, nullptr,
                             nullptr, instance, this))
            return 12;
        MONITORINFO mi{sizeof(mi)};
        GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi);
        fit(GetDpiForWindow(hwnd), mi.rcWork, 0, 0, true);
        theme();
        ShowWindow(hwnd, SW_SHOW);
        UpdateWindow(hwnd);
        SetTimer(hwnd, GuardTimer, 3000, nullptr);
        apply(false);
        MSG msg;
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        shutdown();
        return 0;
    }
};
