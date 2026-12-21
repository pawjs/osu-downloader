#include <windows.h>
#include <commctrl.h>
#include <objbase.h>
#include "gui.hpp"

int WINAPI wWinMain(HINSTANCE hinst, HINSTANCE, PWSTR, int) {
    INITCOMMONCONTROLSEX icc = {};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);

    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    MainWindow window;
    if (!window.create(hinst)) {
        MessageBoxW(nullptr, L"Failed to create window", L"Error", MB_OK | MB_ICONERROR);
        return 1;
    }

    int result = window.run();
    CoUninitialize();
    return result;
}
