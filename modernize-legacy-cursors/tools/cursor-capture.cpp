// Capture only our own test surface. The installed mod is never reconfigured.
#include "test-host.h"
#include <gdiplus.h>

constexpr int width = 840, height = 198;
constexpr COLORREF light = RGB(245, 247, 251), dark = RGB(34, 40, 54);
constexpr COLORREF ink = RGB(25, 36, 54);
HCURSOR samples[7][3];
int current;

void RectFill(HDC dc, RECT area, COLORREF color) {
    SetDCBrushColor(dc, color);
    FillRect(dc, &area, (HBRUSH)GetStockObject(DC_BRUSH));
}

void Text(HDC dc, int x, int y, PCWSTR label, int size, COLORREF color, int weight) {
    HFONT f = CreateFontW(-size, 0, 0, 0, weight, FALSE, FALSE, FALSE,
                          DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
    auto old = SelectObject(dc, f);
    SetTextColor(dc, color);
    TextOutW(dc, x, y, label, lstrlenW(label));
    SelectObject(dc, old);
    DeleteObject(f);
}

void Paint(HDC dc) {
    SetBkMode(dc, TRANSPARENT);
    RectFill(dc, {0,0,width,height}, RGB(255,255,255));
    RectFill(dc, {0,height-1,width,height}, RGB(217,222,230));
    const auto& test = cases[current];
    Text(dc, 22, 24, test.label, 22, ink, 600);
    wchar_t id[40];
    swprintf(id, 40, L"ole32.dll   #%d", test.id);
    Text(dc, 23, 58, id, 15, RGB(78,94,118), 400);
    Text(dc, 23, 126, L"Native size", 14, RGB(78,94,118), 400);
    for (int j = 0; j < 3; ++j) {
        auto cursor = samples[current][j];
        int x = 180 + j * 218;
        PCWSTR headings[] = {L"Original", L"Badges off", L"Badges on"};
        Text(dc, x, 17, headings[j], 17, ink, 600);
        DrawIconEx(dc, 23 + j * 48, 150, cursor, 0, 0, 0, nullptr, DI_NORMAL);
        // Magnify the actual native rendering without resampling its colors.
        ArrowImage image;
        assert(image.Read(cursor));
        HDC temp = CreateCompatibleDC(dc);
        HBITMAP bm = CreateCompatibleBitmap(dc, image.w, image.h);
        auto old = SelectObject(temp, bm);
        for (int k = 0; k < 2; ++k) {
            COLORREF color = k ? dark : light;
            int left = x + k * 102;
            RectFill(dc, {left, 50, left+102, 176}, color);
            RectFill(temp, {0,0,image.w,image.h}, color);
            assert(DrawIconEx(temp, 0, 0, cursor, image.w, image.h, 0, nullptr, DI_NORMAL));
            StretchBlt(dc, left+3, 65, 96, 96, temp, 0, 0, image.w, image.h, SRCCOPY);
        }
        SelectObject(temp, old);
        DeleteObject(bm);
        DeleteDC(temp);
    }
}

LRESULT CALLBACK CaptureProc(HWND window, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_PRINT || msg == WM_PRINTCLIENT) {
        Paint((HDC)wp);
        return 0;
    }
    return DefWindowProcW(window, msg, wp, lp);
}

int main() {
    SetProcessDPIAware();
    assert(Wh_ModInit());
    auto saved = GetCursor();
    for (int i = 0; i < 7; ++i) {
        samples[i][0] = cases[i].input();
        for (int mode = 0; mode <= 1; ++mode) {
            badges = mode;
            Wh_ModSettingsChanged();
            hook(samples[i][0]);
            SetCursor(received);
            samples[i][1+mode] = GetCursor();
            assert(SameImage(samples[i][1+mode], Expected(cases[i], badges)));
        }
    }
    SetCursor(saved);
    Gdiplus::GdiplusStartupInput startup;
    ULONG_PTR token;
    assert(Gdiplus::GdiplusStartup(&token, &startup, nullptr) == Gdiplus::Ok);
    CLSID png = {0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
    WNDCLASSW wc{};
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpfnWndProc = CaptureProc;
    wc.lpszClassName = L"CursorCapture";
    assert(RegisterClassW(&wc));
    HWND window = CreateWindowW(wc.lpszClassName,L"",WS_POPUP,0,0,width,height,
                                nullptr,nullptr,wc.hInstance,nullptr);
    assert(window);
    HDC display = GetDC(window);
    HDC dc = CreateCompatibleDC(display);
    HDC sheet = CreateCompatibleDC(display);
    auto row = CreateCompatibleBitmap(display,width,height);
    auto all = CreateCompatibleBitmap(display,width,7*height);
    auto prev = SelectObject(dc,row);
    auto prevAll = SelectObject(sheet,all);
    PCWSTR names[] = {L"01-disallowed.png",L"02-move.png",L"03-copy.png",L"04-link.png",
                       L"05-move-mono.png",L"06-copy-mono.png",L"07-link-mono.png"};
    for (current = 0; current < 7; ++current) {
        SendMessageW(window, WM_PRINTCLIENT, (WPARAM)dc, PRF_CLIENT);
        assert(GetPixel(dc, 2, 2) == RGB(255,255,255) && GetPixel(dc, 300, 55) == dark);
        BitBlt(sheet,0,current*height,width,height,dc,0,0,SRCCOPY);
        SelectObject(dc,prev);
        Gdiplus::Bitmap bitmap(row,nullptr);
        assert(bitmap.Save(names[current],&png,nullptr) == Gdiplus::Ok);
        SelectObject(dc,row);
    }
    SelectObject(dc,prev);
    SelectObject(sheet,prevAll);
    {
        Gdiplus::Bitmap bitmap(all,nullptr);
        assert(bitmap.Save(L"overview.png",&png,nullptr) == Gdiplus::Ok);
    }
    DeleteObject(row);
    DeleteObject(all);
    DeleteDC(dc);
    DeleteDC(sheet);
    ReleaseDC(window,display);
    DestroyWindow(window);
    Gdiplus::GdiplusShutdown(token);
    Wh_ModUninit();
    puts("Saved seven screenshots and overview.png");
}


