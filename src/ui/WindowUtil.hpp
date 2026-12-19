#pragma once

// Tiny platform helper: really MAXIMISE / restore the window (SFML has no call for it).
// On non-Windows systems these do nothing.

#include <cstdint>
#include <string>
#include <type_traits>

namespace winutil {

// Shows an error in a message box (the program has no console window).
void showError(const std::string& title, const std::string& text);

void showMaximized(void* nativeHandle);
void showNormal(void* nativeHandle);

template <class Handle>
void* toPointer(Handle h) {
    if constexpr (std::is_pointer_v<Handle>) return reinterpret_cast<void*>(h);
    else return reinterpret_cast<void*>(static_cast<std::uintptr_t>(h));
}

template <class Handle> void maximize(Handle h) { showMaximized(toPointer(h)); }
template <class Handle> void restore(Handle h) { showNormal(toPointer(h)); }

}  // namespace winutil
