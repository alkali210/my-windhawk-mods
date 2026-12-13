#pragma once
// Exercise the registered hook with real Windows resources in this process.
// Capture its argument instead of changing the desktop cursor.
#include <windows.h>
#include <cassert>
#include <vector>
#include <cstdio>
#include <cwchar>
#include "cursor-cases.h"

static PCWSTR disabled = L"";
static bool logging;
static bool badges;
static int logs;
static HCURSOR received;
static decltype(&SetCursor) hook;

static HCURSOR WINAPI Capture(HCURSOR cursor) {
    HCURSOR previous = received;
    received = cursor;
    return previous;
}

struct TestMapping {
    PCWSTR module, resource, replacement;
};
static std::vector<TestMapping> mappings;
static int stringsHeld;
PCWSTR Wh_GetStringSetting(PCWSTR format, int index, PCWSTR field) {
    assert(!wcscmp(format, L"customMappings[%d].%ls"));
    ++stringsHeld;
    if (size_t(index) >= mappings.size())
        return L"";
    auto& row = mappings[index];
    if (!wcscmp(field, L"module"))
        return row.module;
    if (!wcscmp(field, L"resource"))
        return row.resource;
    assert(!wcscmp(field, L"replacement"));
    return row.replacement;
}
void Wh_FreeStringSetting(PCWSTR) {
    --stringsHeld;
}

int Wh_GetIntSetting(PCWSTR key) {
    if (!wcscmp(key, L"showBadges"))
        return badges;
    return wcscmp(key, disabled) != 0;
}
void Wh_Log(PCWSTR, ...) {
    if (logging)
        ++logs;
}
BOOL Wh_SetFunctionHook(void* target, void* callback, void** original) {
    assert(target == reinterpret_cast<void*>(SetCursor));
    hook = reinterpret_cast<decltype(hook)>(callback);
    *original = reinterpret_cast<void*>(Capture);
    return TRUE;
}

#define WH_EDITING
#define WH_MOD_ID L"isolated@modernize-legacy-cursors"
#include "../modernize-legacy-cursors.wh.cpp"

// Compare pixels and hotspot, as separately created cursors have different handles.
static bool SameImage(HCURSOR a, HCURSOR b) {
    if (!a || !b)
        return false;
    if (a == b)
        return true;
    ArrowImage x, y;
    return x.Read(a) && y.Read(b) && x.hash == y.hash;
}

static HCURSOR Expected(const CursorCase& c, bool show) {
    if (show && c.module && c.id >= 2 && c.id <= 7) {
        constexpr unsigned actions[] = {Move, Copy, Link};
        return Badged(c.expected(), actions[(c.id - 2) % 3]);
    }
    return c.expected();
}
