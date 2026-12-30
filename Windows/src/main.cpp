#include "window.hpp"
#include "test.hpp"

static int launch(HINSTANCE instance, int argc, wchar_t** argv) {
    if (argc == 4 && !wcscmp(argv[1], L"--guard")) {
        wchar_t* end = nullptr;
        auto n = wcstoull(argv[2], &end, 10);
        if (!n || !end || *end) return 2;
        auto ready = wcstoull(argv[3], &end, 10);
        return (end && *end == 0 && ready) ? watch((HANDLE)(uintptr_t)n, (HANDLE)(uintptr_t)ready) : 2;
    }
    bool test = argc > 1 && !wcscmp(argv[1], L"--self-test");
    const bool preview = argc == 2 && !wcscmp(argv[1], L"--preview");
    if (argc != 1 && !preview && (!test || argc > 3)) return 2;
    DWORD session = 0;
    if (!test && (!ProcessIdToSessionId(GetCurrentProcessId(), &session) || session == 0)) return 3;
    GdiplusStartupInput input;
    ULONG_PTR gdip = 0;
    if (GdiplusStartup(&gdip, &input, nullptr) != Ok) return 4;
    HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    int result = 0;
    if (test)
        result = testApp(argc == 3 ? argv[2] : nullptr);
    else {
        HANDLE mutex = CreateMutexW(nullptr, FALSE, L"Local\\ZhuaZhuaCursor.Win32.Single.v1");
        if (!mutex)
            result = 5;
        else {
            if (GetLastError() == ERROR_ALREADY_EXISTS) {
                HWND other = FindWindowW(WinClass, nullptr);
                if (other) {
                    ShowWindowAsync(other, SW_RESTORE);
                    SetForegroundWindow(other);
                }
            } else {
                Window app;
                app.ui.enabled = !preview;
                result = app.run(instance);
                if (result)
                    MessageBoxW(nullptr, L"无法加载界面或内置图案，请重新解压完整的程序。", AppName,
                                MB_ICONERROR);
            }
            CloseHandle(mutex);
        }
    }
    if (SUCCEEDED(com)) CoUninitialize();
    GdiplusShutdown(gdip);
    return result;
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int) {
    int argc = 0;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv || argc < 1) return 2;
    int status = launch(instance, argc, argv);
    LocalFree(argv);
    return status;
}
