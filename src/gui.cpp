#include "gui.hpp"
#include "downloader.hpp"
#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <commdlg.h>
#include <fstream>
#include <thread>
#include <sstream>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "shlwapi.lib")

#define IDC_INPUT 1001
#define IDC_MODE 1002
#define IDC_PROXY 1003
#define IDC_FOLDER 1004
#define IDC_LOG 1005
#define IDC_PROGRESS 1006
#define IDC_STATUS 1007
#define IDC_BTN_FILE 1008
#define IDC_BTN_FOLDER 1009
#define IDC_BTN_START 1010
#define IDC_BTN_CLEAR 1011
#define IDC_COLLECTOR_ID 1012

const wchar_t CLASS_NAME[] = L"OsuDownloaderClass";
const COLORREF BG_COLOR = RGB(255, 255, 255);
const COLORREF ACCENT_COLOR = RGB(255, 102, 170);
const COLORREF LIGHT_ACCENT = RGB(255, 230, 240);
const COLORREF TEXT_COLOR = RGB(0, 0, 0);

MainWindow* g_window = nullptr;

LRESULT CALLBACK MainWindow::proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_CREATE) {
        MainWindow* self = (MainWindow*)((CREATESTRUCT*)lp)->lpCreateParams;
        SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)self);
        self->hwnd_ = hwnd;
    }

    MainWindow* self = (MainWindow*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
    if (self) return self->handle(msg, wp, lp);
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT MainWindow::handle(UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd_, &ps);
        HBRUSH brush = CreateSolidBrush(BG_COLOR);
        FillRect(hdc, &ps.rcPaint, brush);
        DeleteObject(brush);
        EndPaint(hwnd_, &ps);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wp) == IDC_BTN_FILE) {
            OPENFILENAMEW ofn = {};
            wchar_t szFile[MAX_PATH] = {};
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd_;
            ofn.lpstrFile = szFile;
            ofn.nMaxFile = MAX_PATH;
            ofn.lpstrFilter = L"Text Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
            ofn.nFilterIndex = 1;
            if (GetOpenFileNameW(&ofn)) {
                SetWindowTextW(input_, szFile);
            }
        }
        else if (LOWORD(wp) == IDC_BTN_FOLDER) {
            BROWSEINFOW bi = {};
            bi.hwndOwner = hwnd_;
            bi.lpszTitle = L"Select download folder";
            bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
            PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi);
            if (pidl) {
                wchar_t path[MAX_PATH] = {};
                SHGetPathFromIDListW(pidl, path);
                SetWindowTextW(folder_, path);
                CoTaskMemFree(pidl);
            }
        }
        else if (LOWORD(wp) == IDC_BTN_START) {
            start();
        }
        else if (LOWORD(wp) == IDC_BTN_CLEAR) {
            SetWindowTextW(log_, L"");
            status_ = GetDlgItem(hwnd_, IDC_STATUS);
            SetWindowTextW(status_, L"Ready");
        }
        break;
    case WM_CLOSE:
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProcW(hwnd_, msg, wp, lp);
    }
    return 0;
}

void MainWindow::append(const std::wstring& text) {
    int len = GetWindowTextLengthW(log_);
    SetWindowTextW(log_, (text + L"\r\n").c_str());
    SendMessageW(log_, EM_SETSEL, len, len);
}

void MainWindow::start() {
    wchar_t input_path[MAX_PATH] = {}, collector_id[50] = {}, folder_path[MAX_PATH] = {};
    GetWindowTextW(input_, input_path, MAX_PATH);
    GetWindowTextW(GetDlgItem(hwnd_, IDC_COLLECTOR_ID), collector_id, 50);
    GetWindowTextW(folder_, folder_path, MAX_PATH);

    if (wcslen(folder_path) == 0) {
        append(L"ERROR: Select download folder!");
        return;
    }

    std::thread([this, input_path, collector_id, folder_path]() {
        DownloadOptions opt;
        opt.folder = folder_path;
        opt.http.proxy = L"";
        wchar_t proxy[256] = {};
        GetWindowTextW(proxy_, proxy, 256);
        if (wcslen(proxy) > 0) {
            opt.http.proxy = proxy;
        }

        Downloader downloader(opt);
        int collector_num = 0;

        // Load from text file
        if (wcslen(input_path) > 0) {
            std::wifstream file(input_path);
            std::wstring line;
            int count = 0;
            while (std::getline(file, line) && count < 1000) {
                // Parse beatmapset ID from URL or direct number
                int id = 0;
                if (line.find(L"beatmapsets/") != std::wstring::npos) {
                    size_t pos = line.find(L"beatmapsets/") + 12;
                    id = std::stoi(line.substr(pos));
                } else {
                    id = std::stoi(line);
                }

                if (id > 0) {
                    std::wstring msg;
                    downloader.download(id, msg);
                    append(msg);
                    count++;
                }
            }
            append(L"Downloaded " + std::to_wstring(count) + L" beatmaps from file");
        }

        // Load from osu collector
        if (wcslen(collector_id) > 0) {
            collector_num = std::stoi(collector_id);
            std::wstring diag;
            auto ids = downloader.collection(collector_num, diag);
            append(diag);

            for (int id : ids) {
                std::wstring msg;
                downloader.download(id, msg);
                append(msg);
            }
        }

        append(L"Download complete!");
        SetWindowTextW(status_, L"Complete");
    }).detach();
}

bool MainWindow::create(HINSTANCE hinst) {
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = proc;
    wc.hInstance = hinst;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(BG_COLOR);

    RegisterClassExW(&wc);

    hwnd_ = CreateWindowExW(0, CLASS_NAME, L"osu! Downloader",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 800, 700,
        nullptr, nullptr, hinst, this);

    if (!hwnd_) return false;

    // Create UI elements
    HFONT font = CreateFontW(14, 0, 0, 0, FW_NORMAL, 0, 0, 0,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH, L"Segoe UI");

    // Title
    CreateWindowW(L"STATIC", L"osu! Beatmap Downloader",
        WS_CHILD | WS_VISIBLE | SS_CENTER, 10, 10, 780, 30,
        hwnd_, nullptr, nullptr, nullptr);

    // File input label
    CreateWindowW(L"STATIC", L"Links file (txt):",
        WS_CHILD | WS_VISIBLE, 10, 50, 150, 20,
        hwnd_, nullptr, nullptr, nullptr);

    input_ = CreateWindowW(L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_READONLY, 10, 70, 550, 25,
        hwnd_, nullptr, nullptr, nullptr);

    CreateWindowW(L"BUTTON", L"Browse",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 570, 70, 80, 25,
        hwnd_, (HMENU)IDC_BTN_FILE, nullptr, nullptr);

    // Collector ID
    CreateWindowW(L"STATIC", L"osu Collector ID:",
        WS_CHILD | WS_VISIBLE, 10, 105, 150, 20,
        hwnd_, nullptr, nullptr, nullptr);

    CreateWindowW(L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_BORDER, 10, 125, 200, 25,
        hwnd_, (HMENU)IDC_COLLECTOR_ID, nullptr, nullptr);

    // Folder selection label
    CreateWindowW(L"STATIC", L"Save to folder:",
        WS_CHILD | WS_VISIBLE, 10, 160, 150, 20,
        hwnd_, nullptr, nullptr, nullptr);

    folder_ = CreateWindowW(L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_READONLY, 10, 180, 550, 25,
        hwnd_, nullptr, nullptr, nullptr);

    CreateWindowW(L"BUTTON", L"Browse",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 570, 180, 80, 25,
        hwnd_, (HMENU)IDC_BTN_FOLDER, nullptr, nullptr);

    // Proxy label
    CreateWindowW(L"STATIC", L"Proxy (optional):",
        WS_CHILD | WS_VISIBLE, 10, 215, 150, 20,
        hwnd_, nullptr, nullptr, nullptr);

    proxy_ = CreateWindowW(L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_BORDER, 10, 235, 350, 25,
        hwnd_, nullptr, nullptr, nullptr);

    // Start button
    HWND btn_start = CreateWindowW(L"BUTTON", L"Download",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 10, 270, 100, 35,
        hwnd_, (HMENU)IDC_BTN_START, nullptr, nullptr);

    // Clear button
    CreateWindowW(L"BUTTON", L"Clear Log",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 120, 270, 100, 35,
        hwnd_, (HMENU)IDC_BTN_CLEAR, nullptr, nullptr);

    // Status
    status_ = CreateWindowW(L"STATIC", L"Ready",
        WS_CHILD | WS_VISIBLE, 350, 280, 300, 20,
        hwnd_, (HMENU)IDC_STATUS, nullptr, nullptr);

    // Progress bar
    progress_ = CreateWindowW(PROGRESS_CLASSW, L"",
        WS_CHILD | WS_VISIBLE, 10, 310, 640, 20,
        hwnd_, (HMENU)IDC_PROGRESS, nullptr, nullptr);

    // Log text area
    log_ = CreateWindowW(L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_READONLY,
        10, 340, 760, 330,
        hwnd_, (HMENU)IDC_LOG, nullptr, nullptr);

    SendMessageW(btn_start, WM_SETFONT, (WPARAM)font, TRUE);
    SendMessageW(log_, WM_SETFONT, (WPARAM)font, TRUE);

    ShowWindow(hwnd_, SW_SHOW);
    return true;
}

int MainWindow::run() {
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
