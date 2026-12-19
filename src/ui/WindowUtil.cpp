#include "WindowUtil.hpp"

#include <iostream>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace winutil {

void showError(const std::string& title, const std::string& text) {
#ifdef _WIN32
    MessageBoxA(nullptr, text.c_str(), title.c_str(), MB_OK | MB_ICONERROR);
#else
    std::cerr << title << ": " << text << "\n";
#endif
}

void showMaximized(void* h) {
#ifdef _WIN32
    if (h) ShowWindow(static_cast<HWND>(h), SW_MAXIMIZE);
#else
    (void)h;
#endif
}

void showNormal(void* h) {
#ifdef _WIN32
    if (h) ShowWindow(static_cast<HWND>(h), SW_RESTORE);
#else
    (void)h;
#endif
}

}  // namespace winutil
