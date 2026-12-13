#pragma once
#include <windows.h>

// Each case defines the expected result independently of the implementation.
// A null module selects a system cursor.
struct CursorCase {
    PCWSTR label;
    PCWSTR module;
    int id;
    PCWSTR replacement;
    PCWSTR setting;

    HCURSOR input() const {
        // Keep these few resource modules loaded for the test process lifetime.
        HMODULE handle = nullptr;
        if (module) {
            handle = GetModuleHandleW(module);
            if (!handle) handle = LoadLibraryExW(module, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
            if (!handle) return nullptr;
        }
        return LoadCursorW(handle, MAKEINTRESOURCEW(id));
    }
    HCURSOR expected() const { return LoadCursorW(nullptr, replacement); }
};

inline const CursorCase cases[] = {
    {L"Disallowed", L"ole32.dll", 1, IDC_NO, L"replaceNoDrop"},
    {L"Move", L"ole32.dll", 2, IDC_ARROW, L"replaceMove"},
    {L"Copy", L"ole32.dll", 3, IDC_ARROW, L"replaceCopy"},
    {L"Link", L"ole32.dll", 4, IDC_ARROW, L"replaceLink"},
    {L"Move (mono)", L"ole32.dll", 5, IDC_ARROW, L"replaceMove"},
    {L"Copy (mono)", L"ole32.dll", 6, IDC_ARROW, L"replaceCopy"},
    {L"Link (mono)", L"ole32.dll", 7, IDC_ARROW, L"replaceLink"},
    {L"Hand", nullptr, 32649, IDC_HAND, nullptr},
    {L"Text", nullptr, 32513, IDC_IBEAM, nullptr},
};
