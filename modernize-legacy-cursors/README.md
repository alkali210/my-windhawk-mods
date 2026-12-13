# Modernize Legacy Cursors

Use your Windows pointer scheme for classic drag-and-drop cursors and other
cursor resources you choose. No system files or pointer settings are modified.

Future versions may include built-in replacements for cursors from other Windows system DLLs.

## Drag and drop

Start a drag in an application that uses the default OLE cursors. Move shows
a right arrow, copy a plus sign and link a diagonal arrow. Disallowed drops
use Unavailable. Turn off action badges for a plain arrow or to preserve
animation. Badges use a static frame and are omitted for pointers with
inverted pixels. Disable an action to keep its original feedback.
These settings only affect what the pointer looks like.

## Custom cursor mappings

1. Enable Windhawk debug logging for this mod in the source application.
   Trigger the cursor and find its module and resource ID in the log.
   If the ID is zero, use the resource name instead. Logs may contain local paths.
2. Add a row under **Custom cursor mappings**. Enter the module file name
   or full path, the decimal group ID (1 to 65535) or name, and a replacement.
3. Save settings and trigger the cursor again. You can turn off debug logging.

For example, set **Module** to `ole32.dll`, **Cursor resource** to `3` and
**Replacement** to **Normal Select** to hide just the white copy badge.
Choose **Keep original** to restore the legacy cursor for that resource.

Matches ignore case. The first matching row wins, even if the corresponding
built-in action is disabled. Custom replacements never add badges. Blank rows
are ignored. Rules apply to all included processes. Use a full module path
to distinguish files with the same name.

Resource IDs can vary by Windows version. The mod only handles cursors passed
to SetCursor with identifiable resources. Custom drag images, software-rendered
pointers and cursors created at runtime may remain unchanged.

Badges use a static frame of the current pointer and keep its hotspot.
If the badge would cover the hotspot or the pointer cannot be composited,
the mod uses the plain pointer. The process retains up to 24 generated
cursors until unload to avoid invalidating handles during a drag. New
styles beyond that limit use the plain pointer until the mod reloads.

![OLE cursor comparisons on light and dark backgrounds](screenshots/overview.png)

## Development

Run these commands from this directory on Windows with Python 3 and Windhawk
installed. Pass `--windhawk "D:\Windhawk"` for a custom installation.
Builds go to `build/`. These commands do not install or update a mod.

| Command | What it tests |
| --- | --- |
| `python tools/build.py --test` | Builds x64 and x86 DLLs and tests the working source with real cursor resources and a simulated Windhawk API. |
| `python tools/build.py --live` | Tests the installed mod in separate x64 and x86 processes. Requires all four actions enabled and both gallery executables included in Windhawk. |
| `python tools/build.py --visual 64` | Opens the interactive x64 gallery. Use `32` for x86. |

| `python tools/build.py --screenshots` | Capture all seven OLE resources with badges off and on using the working source and the current Windows scheme. |

The capture host runs the local hook, sets its output on the test thread,
then draws the cursor returned by GetCursor. It captures its own window
with WM_PRINTCLIENT. This overwrites the PNGs in `screenshots/`.
The left column shows native cursors. The larger previews use bicubic
interpolation. The 2x capture includes a combined move, copy and link
comparison in `screenshots/drag-actions.png` for the mod catalog.

Use `--test --live` together after updating the installed mod. Both checks
exit nonzero on failure. The live host calls SetCursor and reads GetCursor
on its own thread. It does not load the freshly built DLL or simulate an
OLE drag loop. Keep a real drag in the source application as a final check.

For quick visual checks, reopen `build/cursor-gallery-64.exe` directly.
Hover a row to try the original resource. The three previews show the
original, expected and observed cursors at a fixed size. Press B to toggle the expected badge mode or pass `--plain` with
`--live` or `--visual` to expect badges off. F5 refreshes all
results. Page Up and Page Down change pages. DIFF is expected when an
action is disabled. MISSING indicates no cursor was observed.

## Adding a rule

1. Confirm the module and group cursor ID with Windhawk debug logging.
2. Add a row in `tools/cursor-cases.h` with the expected system cursor and
   setting key. Use a null module for system cursors and a null setting for
   unchanged controls. Resource availability can vary across Windows builds.
3. Run `--test` to reproduce the mismatch, implement the rule, then rerun.
4. Update the installed source in Windhawk and check `--live` and the gallery.
