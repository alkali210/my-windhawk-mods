#include <windows.h>
// Advance the cache clock without sleeping or changing mod settings.
static ULONGLONG ticks = 10000;
#define GetTickCount64() ticks
#include <thread>
#include "test-host.h"
#undef GetTickCount64

static void Check(HCURSOR input, HCURSOR expected) {
    HCURSOR previous = received;
    SetLastError(1234);
    HCURSOR result = hook(input);
    assert(GetLastError() == 1234);
    assert(result == previous && received == expected);
}

static void CheckMappings(HMODULE ole) {
    auto copy = LoadCursorW(ole, MAKEINTRESOURCEW(3));
    auto arrow = LoadCursorW(nullptr, IDC_ARROW);
    auto hand = LoadCursorW(nullptr, IDC_HAND);
    auto text = LoadCursorW(nullptr, IDC_IBEAM);
    auto rich = LoadLibraryExW(L"riched20.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    assert(rich);
    auto margin = LoadCursorW(rich, MAKEINTRESOURCEW(105));
    assert(margin && margin != text);
    wchar_t path[MAX_PATH];
    assert(GetModuleFileNameW(ole, path, MAX_PATH));

    mappings = {{L"", L"", L"arrow"},
                {L"ole32.dll", L"#65539", L"help"},
                {L"ole32.dll", L"3", L"invalid"},
                {LR"(C:\other\ole32.dll)", L"3", L"wait"},
                {L"OLE32.dll ", L" #3", L"hand"},
                {L"ole32.dll", L"3", L"wait"},
                {L"riched20.dll", L"105", L"ibeam"}};
    disabled = L"replaceCopy";
    badges = true;
    Wh_ModSettingsChanged();
    Check(copy, hand);
    Check(margin, text);
    disabled = L"";
    mappings = {{path, L"3", L"original"}};
    Wh_ModSettingsChanged();
    Check(copy, copy);
    Check(margin, margin);
    mappings = {{L"ole32.dll", L"3", L"arrow"}, {L"demo.dll", L"MyCursor", L"sizeWE"}};
    Wh_ModSettingsChanged();
    Check(copy, arrow);
    ICONINFOEXW named{};
    wcscpy(named.szModName, LR"(D:\folder\demo.dll)");
    wcscpy(named.szResName, L"MYCURSOR");
    assert(Match(named, g_settings).target == IDC_SIZEWE);
    named.fIcon = TRUE;
    assert(!Match(named, g_settings).target);
    Rule rule;
    for (auto invalid : {L"", L"#", L"0", L"#-2", L"65536", L"999999999999999"})
        assert(!ParseResource(rule, invalid));
    assert(ParseResource(rule, L"65535") && rule.id == 65535);
    badges = false;
    for (const auto& t : targets) {
        mappings = {{L"ole32.dll", L"3", t.key}};
        Wh_ModSettingsChanged();
        auto expected = t.cursor ? LoadCursorW(nullptr, t.cursor) : nullptr;
        Check(copy, expected ? expected : copy);
    }
    // The reader thread keeps the same cursor and clock across settings changes.
    // It must never observe a stale pointer into the previous rule vector.
    mappings = {{L"ole32.dll", L"3", L"hand"}};
    Wh_ModSettingsChanged();
    std::atomic<int> phase{0};
    std::thread reader([&] {
        Check(copy, hand);
        phase.store(1);
        while (phase.load() == 1) {
            hook(copy);
            assert(received == hand || received == text);
        }
        Check(copy, text);
    });
    while (!phase.load())
        SwitchToThread();
    for (int i = 0; i < 501; ++i) {
        mappings[0].replacement = i % 2 ? L"hand" : L"ibeam";
        Wh_ModSettingsChanged();
    }
    phase.store(2);
    reader.join();
    mappings.clear();
    Wh_ModSettingsChanged();
    Check(copy, arrow);
    assert(!stringsHeld);
    FreeLibrary(rich);
    puts(
        "PASS: real RichEdit cursor, custom targets, names, paths, precedence, reload, "
        "invalid rows");
}

static void CheckBadgeFallback() {
    // Identical AND and XOR bits invert the background at the hotspot.
    BYTE mask[32 * 4]{};
    mask[0] = 0x80;
    auto inverted = CreateCursor(nullptr, 0, 0, 32, 32, mask, mask);
    assert(inverted);
    ArrowImage image;
    assert(!image.Read(inverted));
    const auto start = ticks;
    assert(Badged(inverted, Move) == inverted);
    ++ticks;
    assert(Badged(inverted, Move) == inverted && g_recent[0].checked == start);
    ticks = start + 2000;
    assert(Badged(inverted, Move) == inverted && g_recent[0].checked == ticks);
    DestroyCursor(inverted);
}

int main() {
    HMODULE ole = LoadLibraryW(L"ole32.dll");
    assert(ole && Wh_ModInit());
    CheckMappings(ole);
    Check(nullptr, nullptr);
    for (const auto& test : cases) {
        auto input = test.input();
        auto expected = test.expected();
        assert(input && expected);
        Check(input, expected);
        if (test.setting) {
            assert(input != expected);
            disabled = test.setting;
            Wh_ModSettingsChanged();
            Check(input, input);
            for (const auto& other : cases) {
                if (!other.setting || wcscmp(other.setting, disabled))
                    Check(other.input(), other.expected());
            }
            disabled = L"";
            Wh_ModSettingsChanged();
            Check(input, expected);
        }
    }
    HCURSOR hand = LoadCursorW(nullptr, IDC_HAND);
    HCURSOR arrow = LoadCursorW(nullptr, IDC_ARROW);
    assert(!logs);
    logging = true;
    ticks += 5000;
    Check(hand, hand);
    Check(hand, hand);
    assert(logs == 1);
    HCURSOR copy = LoadCursorW(ole, MAKEINTRESOURCEW(3));
    DWORD before = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    for (int i = 0; i < 1000; ++i) {
        ticks += 5000;
        Check(copy, arrow);
    }
    assert(logs == 1001);
    assert(GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) == before);
    logging = false;
    DWORD userBefore = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
    badges = true;
    Wh_ModSettingsChanged();
    HCURSOR variants[3]{};
    for (const auto& c : cases) {
        auto expected = Expected(c, true);
        Check(c.input(), expected);
        if (!c.module || c.id == 1)
            continue;
        assert(!SameImage(received, arrow));
        ArrowImage src, dst;
        assert(src.Read(arrow) && dst.Read(received));
        assert(src.w == dst.w && src.h == dst.h);
        assert(src.info.xHotspot == dst.info.xHotspot &&
               src.info.yHotspot == dst.info.yHotspot);
        for (int y = 0; y < src.h; ++y)
            for (int x = 0; x < src.w; ++x)
                if (x < src.left || y < src.top || x >= src.left + src.size ||
                    y >= src.top + src.size)
                    assert(src.pixels[y * src.w + x] == dst.pixels[y * src.w + x]);
        if (c.id <= 4)
            variants[c.id - 2] = received;
        else
            assert(received == variants[c.id - 5]);
        disabled = c.setting;
        Wh_ModSettingsChanged();
        Check(c.input(), c.input());
        disabled = L"";
        Wh_ModSettingsChanged();
    }
    for (int i = 0; i < 3; ++i)
        assert(!SameImage(variants[i], variants[(i + 1) % 3]));
    for (int n = 0; n < 1000; ++n)
        Check(copy, variants[1]);
    ticks += 3000;
    Check(copy, variants[1]);
    badges = false;
    Wh_ModSettingsChanged();
    Check(copy, arrow);
    CheckBadgeFallback();
    Wh_ModUninit();
    assert(GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS) == userBefore);
    assert(GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) == before);
    FreeLibrary(ole);
    puts("PASS: OLE 1-7, settings, passthrough, cache, badges, hotspots, GDI handles");
}
