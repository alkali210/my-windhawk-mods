# Explorer Translucent Menus

Apply translucent materials to classic Win32 popup menus in File Explorer.
Windows continues to provide menu items, layout, commands, keyboard navigation,
and shell extensions. Windows 11's modern context menu is left unchanged.

This is an Explorer-only, menu-focused alternative to the archived
[TranslucentFlyouts](https://github.com/ALTaleX531/TranslucentFlyouts) project.
It covers classic popup menus hosted by `explorer.exe`, including desktop and
File Explorer context menus. It leaves the main Explorer window background,
ordinary controls, and other processes unchanged.

## Screenshots

Materials in light and dark themes

![materials](https://raw.githubusercontent.com/alkali210/my-windhawk-mods/main/explorer-translucent-menus/screenshots/01-materials-light-dark.png)

Tint and transparency adjustments

![tint](https://raw.githubusercontent.com/alkali210/my-windhawk-mods/main/explorer-translucent-menus/screenshots/02-tint-transparency.png)

Borders, submenus, hover highlights, and file tooltips

![Borders, submenus, custom hover highlight colors and corner radii, and a translucent file tooltip](https://raw.githubusercontent.com/alkali210/my-windhawk-mods/main/explorer-translucent-menus/screenshots/03-border-highlight.png)

## Requirements

- Windows 11 22H2 or later (build 22621+), 64-bit.
- Desktop composition and Windows transparency effects enabled.
- No other renderer modifying the same Explorer menus.

To open a classic context menu on Windows 11, select **Show more options** or
use **Shift+F10**. Select **Native** to disable all hooks. For a temporary bypass,
enable **Hold Ctrl to bypass** in the settings, then hold **Ctrl** before opening
a menu.

## Materials and Tint

| Material | Tint opacity |
| --- | --- |
| Native | No modifications |
| Solid | Always opaque |
| Transparent | Adjustable, no blur |
| Acrylic | Adjustable tint over blur |
| Modern Acrylic | Adjustable tint color, fixed opacity |
| System Acrylic | Fixed Windows recipe |
| Mica / Mica Alt | Fixed Windows recipes |

Tint opacity changes the material, not text or icons. Theme selection controls
the light or dark palette.

**Match text and symbols to menu theme** is on by default. When **Menu theme**
is explicitly set to Light or Dark, menu text and symbols (including title bar
system command glyphs) use that palette even if another customization mixes
light and dark foreground colors. This includes Shell-drawn captions on the
desktop context menu, with distinct colors for disabled commands.
**Follow Windows** or turning this option off keeps native foreground colors.
Menu item icons are not recolored.

## Hover highlight

**Hover highlight color** accepts `#RRGGBB` (for example, `#FF6A00`),
`accent` to follow the Windows system accent color, or `auto` (default) to keep
the existing light and dark colors; invalid values also use those colors.
Opacity is adjustable separately.
The corner radius and inset are measured in device-independent pixels (DIP).
Enable **Align classic menu highlight margins** to expand the hover highlight
horizontally to the full item row on native Win32/UAH menus (such as the title
bar menu) so left and right margins match the top and bottom edges.
These settings have no effect when highlight opacity is 0 (native highlight).

When upgrading from a version without these groups, re-enter any custom
material, tint, theme, highlight, or click animation values. Windhawk stores
grouped settings under new keys. Settings outside the groups carry over.

## Appearance

**Corner style** controls the `DWM_WINDOW_CORNER_PREFERENCE` applied to
modified menus: **Square**, **Small rounded (`DWMWCP_ROUNDSMALL`, default)**, or
**Large rounded (`DWMWCP_ROUND`)**. Modified tooltips and InfoTips use
`DWMWCP_ROUNDSMALL` whenever rounded corners are enabled (even when menus use
`DWMWCP_ROUND`, matching Windows 11 XAML tooltips), and square corners when set
to **Square**.

Enable **Hide menu border** (enabled by default) to suppress the outline on
modified menus and tooltips completely. When **Hide menu border** is disabled,
**Menu border color** controls the outline: `native` (default) keeps the Windows
theme border, `accent` uses the Windows system accent color, and `#RRGGBB`
(for example, `#FF6A00`) draws a custom DWM border color. Hidden, accent, and
custom color modes suppress the inner GDI/UxTheme outline so there is no double
border, preserve menu dimensions, work with rounded or square corners, and
protect the DWM border attribute from later Shell/UxTheme updates while the
menu is tracked. Native mode and Ctrl bypass retain the complete Windows
appearance.

Enable **Apply material to title bar menu** to also style File Explorer's
window menu, opened by right-clicking the title bar or pressing `Alt+Space`.
It uses the same material, theme, border, corner, highlight, and mouse click
animation settings as context menus. Opening animations and keyboard command
activation remain native.

Enable **Apply material to file information tooltips** to give File Explorer's
file-list and desktop icon InfoTips the same material, tint, theme, corners,
and border setting.
Windows still supplies the text, layout, hover delay, and animations. A
tooltip keeps its material through the native fade-out.

Enable **Apply material to navigation pane label tooltips** to style the full
label that appears when you hover over a truncated name in File Explorer's
navigation pane. Windows still controls when and where the label opens and
how it dismisses. Other navigation, toolbar, and taskbar tooltips are unchanged.

Enable **Apply material to status bar view button tooltips** to style the
tooltips that appear when you hover over the Details and Large thumbnails
buttons in File Explorer's status bar. Other window and toolbar tooltips are
unchanged.

These four options are enabled by default on new installs and can be turned
off independently.

Unloading or reloading the mod clears its state from existing tooltip windows
before they can be reused.

### Menu item click animation

Under **Hover highlight**, **Menu item click animation** offers three choices
after mouse selection:

| Choice | Behavior after clicking a command |
| --- | --- |
| Windows animation | Keep the system selection fade, including its possible black background |
| Close immediately | Dismiss without a selection fade |
| Recreate fade animation (default) | Fade a snapshot of the fully composited item (default 350 ms, configurable via **Click fade duration**) |

Replay captures the visible hover appearance before the pressed-state paint,
including the material, text, and icons. The fade is clipped to the custom
highlight even when Windows drew the item offscreen. The non-interactive
overlay runs on a separate thread, so menu command delivery does not wait
for it to show or finish the fade. By default, a new click fade replaces an
earlier one; enable **Allow overlapping click fades** (off by default) to let
multiple fades play at the same time (useful with longer fade durations).
It respects Windows' selection-fade and UI-effects settings and never changes
global animation preferences.

Instant and Replay use the tracked root menu's `MNS_NOTIFYBYPOS` style for
command notifications and return values, including selections in submenus.

Legacy icon repair converts copied RGB bitmaps to premultiplied alpha. Optional
background removal clears only matching corner-connected white, black, or
magenta regions. Disable background removal for icons with intentional borders.
Transfers that declare per-pixel alpha, and bitmaps with ambiguous partial
alpha, retain the original GDI behavior. The mod does not guess whether an
existing alpha bitmap is straight or premultiplied.

## Scope and rendering approach

This mod keeps the Shell's immersive owner-draw enabled and preserves native
menu layout, commands, and shell extensions. Effects are scoped to supported
classic popups while a menu is tracked. Preparation validates resources before
applying effects and exposes the popup to drawing hooks only after commit.
Only successful state changes are recorded for cleanup. Memory DCs are left
to Windows unless they match the exact target of a synchronous Shell
`WM_DRAWITEM` or native popup drawing message. This preserves the native
opening animation for menus drawn offscreen, including scrollbar context menus.
GDI and UxTheme hooks are installed in Explorer, but forward to Windows outside
a tracked menu. The scope is the popup effect, rather than a replacement for
Explorer's overall interface rendering.

[Translucent Windows](https://windhawk.net/mods/translucent-windows) and
[Win32 UI Modernizer](https://windhawk.net/mods/win32-ui-modernizer) already
offer translucent classic menus. Translucent Windows shares background-effect
configuration between windows and flyouts, with menu drawing integrated into
its broader theme-rendering path. Win32 UI Modernizer lets users disable its
Explorer section and other general features, but its modern menu modes disable
immersive owner-draw and also modernize ComboBox dropdowns.

The purpose of this separate implementation is to provide a dedicated popup
renderer that retains the Shell's owner-draw path and can accompany a separate
Explorer background renderer. Restricting process targets or adding material
presets alone does not provide that rendering behavior. An equivalent mode in
a broader UI mod would need to isolate menu rendering and preserve immersive
owner-draw as well.

## Compatibility

Do not enable this mod alongside another renderer modifying the same Explorer menus.

- **Translucent Windows:** disable **Windows theme custom rendering** and **Flyout effects** to remove its direct flyout rendering.
- **Win32 UI Modernizer:** set **Menus and dropdowns** to **Native (no modernization)**.

Other enabled features may still affect Explorer's shared drawing paths.
To continue using those mods in other applications while avoiding their Explorer hooks,
exclude `explorer.exe` from their targets.

This mod leaves Explorer's main window backdrop untouched and can complement ExplorerBlurMica.
If the selected menu theme is opposite to the system color theme, and ExplorerBlurMica is used, then a mismatch between menu symbols (arrows, dots) and text may be observed in the explorer main window.

Compatible with WinUI Context Menu Animation (disable Fade-in and enable
Translucent Windows compatibility mode).

Including other processes (such as `taskmgr.exe`) can also apply the effects of this
mod to the Win32 menus of those processes. However, this mod is designed for
`explorer.exe` and has not been extensively tested with other processes.

The implementation uses version-dependent Windows interfaces: the composition
attribute exports, UxTheme ordinal 74, the DarkMode::Menu theme, native menu
layout, activation and drawing messages, and Shell window properties. It does not
read private Shell item structures, patch instructions, download symbols, or
replace the menu loop.

## Troubleshooting

Enable log output in Windhawk's Advanced tab to record menu preparation,
material and border application results, native fallback reasons, and cleanup.
There is no separate logging setting in this mod. Native mode registers no
menu hooks, so it reports initialization rather than individual menu openings.

For the title bar option, the initialization line reports `titleBarMenu=1`
when enabled. Look for `Title bar menu` owner, entry, and system-menu lines,
followed by the material result. With Windhawk logging disabled, these lines
are not emitted even if the mod is loaded.

For file-list and desktop icon InfoTips, look for `fileInfoTips=1` at
initialization and a `File InfoTip` line when a tooltip receives the material.
For truncated navigation labels, look for `navigationTooltips=1` and a
`Navigation label tooltip` line.
For status bar view button tooltips, look for `statusBarTooltips=1` and a
`Status bar tooltip` line.
The `Material ... applied=1` log means DWM accepted the backdrop settings;
it does not confirm that the native tooltip background was cleared.

## Credits and license

Informed by [TranslucentFlyouts](https://github.com/ALTaleX531/TranslucentFlyouts),
[Translucent Windows](https://windhawk.net/mods/translucent-windows), and
[Custom Cached Context Menu](https://github.com/Bolt-Scripts/custom-cached-context-menu).
This implementation is distributed under GPL-3.0-or-later.
