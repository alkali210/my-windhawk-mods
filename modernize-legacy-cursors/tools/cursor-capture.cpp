// Capture only our own test surface. The installed mod is never reconfigured.
#include "test-host.h"
#include <gdiplus.h>

constexpr int scale = 2;
constexpr int width = 840 * scale, height = 212 * scale;
constexpr COLORREF light = RGB(245, 247, 251), dark = RGB(34, 40, 54);
constexpr COLORREF ink = RGB(25, 36, 54);
HCURSOR samples[7][3];
int current;

void RectFill(HDC dc, RECT area, COLORREF color) {
    SetDCBrushColor(dc, color);
    FillRect(dc, &area, (HBRUSH)GetStockObject(DC_BRUSH));
}

void Text(HDC dc, int x, int y, PCWSTR label, int size, COLORREF color, int weight) {
    HFONT f = CreateFontW(-size * scale, 0, 0, 0, weight, FALSE, FALSE, FALSE,
                          DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
    auto old = SelectObject(dc, f);
    SetTextColor(dc, color);
    TextOutW(dc, x * scale, y * scale, label, lstrlenW(label));
    SelectObject(dc, old);
    DeleteObject(f);
}

// Render the native cursor against each actual background before filtering.
// This also preserves legacy XOR pixels and avoids dark fringes at the edges.
void Preview(HDC dc, HCURSOR cursor, int x, COLORREF color, int w, int h) {
    const int left = x * scale;
    RectFill(dc, {left, 52 * scale, left + 102 * scale, 188 * scale}, color);
    HDC temp = CreateCompatibleDC(dc);
    HBITMAP bm = CreateCompatibleBitmap(dc, w, h);
    auto old = SelectObject(temp, bm);
    RectFill(temp, {0, 0, w, h}, color);
    assert(DrawIconEx(temp, 0, 0, cursor, w, h, 0, nullptr, DI_NORMAL));
    SelectObject(temp, old);
    DeleteDC(temp);
    {
        Gdiplus::Bitmap source(bm, nullptr);
        Gdiplus::Graphics g(dc);
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        Gdiplus::ImageAttributes edges;
        edges.SetWrapMode(Gdiplus::WrapModeTileFlipXY);
        const int side = 94 * scale;
        const int dx = MulDiv(w, side, (std::max)(w, h));
        const int dy = MulDiv(h, side, (std::max)(w, h));
        Gdiplus::Rect rect(left + 51 * scale - dx / 2, 120 * scale - dy / 2, dx, dy);
        assert(g.DrawImage(&source, rect, 0, 0, w, h, Gdiplus::UnitPixel, &edges) == Gdiplus::Ok);
    }
    DeleteObject(bm);
}

void Paint(HDC dc) {
    SetBkMode(dc, TRANSPARENT);
    RectFill(dc, {0,0,width,height}, RGB(255,255,255));
    RectFill(dc, {0,height-scale,width,height}, RGB(217,222,230));
    const auto& test = cases[current];
    Text(dc, 22, 24, test.label, 21, ink, 600);
    wchar_t id[40];
    swprintf(id, 40, L"ole32.dll   #%d", test.id);
    Text(dc, 23, 56, id, 15, RGB(78,94,118), 400);
    Text(dc, 23, 120, L"Native size", 14, RGB(78,94,118), 400);
    PCWSTR headings[] = {L"Original", L"Badges off", L"Badges on"};
    for (int j = 0; j < 3; ++j) {
        auto cursor = samples[current][j];
        int x = 180 + j * 218;
        Text(dc, x, 15, headings[j], 17, ink, 600);
        ICONINFO info{};
        BITMAP bm{};
        assert(GetIconInfo(cursor, &info));
        assert(GetObjectW(info.hbmMask, sizeof(bm), &bm));
        const int w = bm.bmWidth, h = bm.bmHeight / (info.hbmColor ? 1 : 2);
        DeleteObject(info.hbmMask);
        if (info.hbmColor) DeleteObject(info.hbmColor);
        int saved = SaveDC(dc);
        int left = (23 + j * 48) * scale;
        IntersectClipRect(dc, left, 146 * scale, left + 47 * scale, height - scale);
        assert(DrawIconEx(dc, left, 150 * scale, cursor, w, h, 0, nullptr, DI_NORMAL));
        RestoreDC(dc, saved);
        Preview(dc, cursor, x, light, w, h);
        Preview(dc, cursor, x + 102, dark, w, h);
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
        assert(GetPixel(dc, 2, 2) == RGB(255,255,255) && GetPixel(dc, 300 * scale, 55 * scale) == dark);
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
        // The catalog preview combines the three actions without the mono duplicates.
        std::unique_ptr<Gdiplus::Bitmap> actions(
            bitmap.Clone(0, height, width, 3 * height, PixelFormat24bppRGB));
        assert(actions && actions->Save(L"drag-actions.png", &png, nullptr) == Gdiplus::Ok);
    }
    DeleteObject(row);
    DeleteObject(all);
    DeleteDC(dc);
    DeleteDC(sheet);
    ReleaseDC(window,display);
    DestroyWindow(window);
    Gdiplus::GdiplusShutdown(token);
    Wh_ModUninit();
    puts("Saved seven screenshots plus overview.png and drag-actions.png");
}


