// Standalone host. Only the installed Windhawk mod can change these results.
#include "test-host.h"
static bool show = true;
#include <cstdio>
#include <cstring>
#include <iterator>

constexpr int top = 76, rowHeight = 56, width = 620;
constexpr int count = std::size(cases);
constexpr int pageSize = 9;
int firstRow;
HCURSOR observed[count]{};

bool Matches(int i) {
    return SameImage(observed[i], Expected(cases[i], show));
}

void Probe(int i) {
    auto input = cases[i].input();
    if (input) SetCursor(input);
    observed[i] = input ? GetCursor() : nullptr;
}

bool RunChecks(bool report) {
    auto saved = GetCursor();
    bool ok = true;
    for (int i = 0; i < count; ++i) {
        Probe(i);
        ok &= Matches(i);
        if (report)
            std::printf("%s %ls #%d (%ls) input=%p expected=%p observed=%p\n",
                        Matches(i) ? "PASS" : "FAIL",
                        cases[i].module ? cases[i].module : L"system",
                        cases[i].id, cases[i].label, (void*)cases[i].input(),
                        (void*)Expected(cases[i], show), (void*)observed[i]);
    }
    SetCursor(saved);
    return ok;
}

void DrawGallery(HWND window) {
    PAINTSTRUCT ps{};
    HDC dc = BeginPaint(window, &ps);
    auto old = SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
    SetBkMode(dc, TRANSPARENT);
    auto label = [dc](int x, int y, PCWSTR text) {
        TextOutW(dc, x, y, text, lstrlenW(text));
    };
    label(16, 14, L"Hover to test   |   F5 to refresh   |   PgUp / PgDn to browse   |   B toggles expected badges");
    label(16, 50, L"Resource");
    label(150, 50, L"Action");
    label(278, 50, L"Original");
    label(375, 50, L"Expected");
    label(470, 50, L"Observed");
    label(554, 50, L"Result");
    for (int i = firstRow; i < count && i < firstRow + pageSize; ++i) {
        int y = top + (i - firstRow) * rowHeight;
        RECT row{0, y, width, y + rowHeight};
        if (!(i % 2)) FillRect(dc, &row, GetSysColorBrush(COLOR_BTNFACE));
        wchar_t resource[64];
        swprintf(resource, 64, L"%ls #%d", cases[i].module ? cases[i].module : L"system", cases[i].id);
        label(16, y + 19, resource);
        label(150, y + 19, cases[i].label);
        auto icon = [dc, y](int x, HCURSOR cursor) {
            if (cursor) DrawIconEx(dc, x, y + 8, cursor, 40, 40, 0, nullptr, DI_NORMAL);
        };
        icon(280, cases[i].input());
        icon(380, Expected(cases[i], show));
        icon(475, observed[i]);
        label(554, y + 19, Matches(i) ? L"PASS" : observed[i] ? L"DIFF" : L"MISSING");
    }
    SelectObject(dc, old);
    EndPaint(window, &ps);
}

LRESULT CALLBACK WindowProc(HWND window, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_SETCURSOR && LOWORD(lp) == HTCLIENT) {
        POINT pt{};
        GetCursorPos(&pt);
        ScreenToClient(window, &pt);
        if (pt.y >= top && firstRow + (pt.y - top) / rowHeight < count) {
            int i = firstRow + (pt.y - top) / rowHeight;
            auto last = observed[i];
            Probe(i);
            if (last != observed[i]) InvalidateRect(window, nullptr, TRUE);
            if (observed[i]) return TRUE;
        }
    } else if (msg == WM_KEYDOWN && wp == 'B') {
        show = !show;
        RunChecks(false);
        InvalidateRect(window, nullptr, TRUE);
        return 0;
    } else if (msg == WM_KEYDOWN && wp == VK_F5) {
        RunChecks(false);
        InvalidateRect(window, nullptr, TRUE);
        return 0;
    } else if (msg == WM_KEYDOWN && (wp == VK_NEXT || wp == VK_PRIOR)) {
        if (wp == VK_NEXT && firstRow + pageSize < count) firstRow += pageSize;
        if (wp == VK_PRIOR && firstRow) firstRow -= pageSize;
        InvalidateRect(window, nullptr, TRUE);
        return 0;
    } else if (msg == WM_PAINT) {
        DrawGallery(window);
        return 0;
    } else if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, msg, wp, lp);
}

int main(int argc, char** argv) {
    show = !(argc > 1 && !strcmp(argv[argc - 1], "--plain"));
    if (argc > 1 && !strcmp(argv[1], "--check")) {
        if (RunChecks(true)) return 0;
        puts("Check Windhawk process inclusion, enabled actions and resource availability.");
        return 1;
    }
    WNDCLASSW wc{};
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpfnWndProc = WindowProc;
    wc.lpszClassName = L"LegacyCursorGallery";
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    if (!RegisterClassW(&wc)) return 1;
    constexpr DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rect{0, 0, width, top + pageSize * rowHeight};
    AdjustWindowRect(&rect, style, FALSE);
    HWND window = CreateWindowW(wc.lpszClassName, L"Legacy Cursor Gallery", style,
                                CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left,
                                rect.bottom - rect.top, nullptr, nullptr, wc.hInstance, nullptr);
    if (!window) return 1;
    RunChecks(false);
    ShowWindow(window, SW_SHOW);
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
