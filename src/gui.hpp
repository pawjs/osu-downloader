#pragma once
#include <windows.h>
#include <string>
class MainWindow { public: bool create(HINSTANCE); int run(); private: HWND hwnd_=nullptr, input_=nullptr, mode_=nullptr, proxy_=nullptr, folder_=nullptr, log_=nullptr, progress_=nullptr, status_=nullptr; static LRESULT CALLBACK proc(HWND,UINT,WPARAM,LPARAM); LRESULT handle(UINT,WPARAM,LPARAM); void start(); void append(const std::wstring&); };