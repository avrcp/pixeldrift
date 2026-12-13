#pragma once
#include <windows.h>
#include "policy.h"

namespace drift {
struct Desktop {
    HWND prog{}, host{}, icons{}, worker{};
    DWORD pid{};
    bool raised=false;
    RECT screen{},work{};
    bool locate();
    bool valid(HWND surface) const;
    bool covered() const;
    bool place(HWND surface) const;
};
} // namespace drift
