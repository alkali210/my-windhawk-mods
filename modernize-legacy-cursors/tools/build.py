"""Build the Windhawk DLLs and optionally run standalone cursor tests."""
import argparse
import os
from pathlib import Path
import re
import subprocess

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("--windhawk", type=Path, default=Path(os.environ.get("ProgramW6432", r"C:\Program Files")) / "Windhawk")
parser.add_argument("--test", action="store_true")
parser.add_argument("--live", action="store_true", help="Check the installed mod with all replacements enabled")
parser.add_argument("--visual", choices=["32", "64"], help="Open the interactive cursor gallery")
parser.add_argument("--plain", action="store_true", help="Expect plain arrows in the live gallery")
parser.add_argument("--screenshots", action="store_true", help="Capture the working source on x64")
args = parser.parse_args()
mode = ["--plain"] if args.plain else []
compiler = args.windhawk / "Compiler/bin/clang++.exe"
engine = max((p for p in (args.windhawk / "Engine").iterdir() if (p / "64/windhawk.lib").exists()),
             key=lambda p: tuple(map(int, re.findall(r"\d+", p.name))))
out = root / "build"
out.mkdir(exist_ok=True)
source = root / "modernize-legacy-cursors.wh.cpp"
code = source.read_text(encoding="utf-8")
header = code.split("// ==/WindhawkMod==", 1)[0].splitlines()[1:]
metadata = {}
for line in header:
    match = re.fullmatch(r"// @(\w+) +(.+)", line)
    if not match:
        raise SystemExit(f"Malformed Windhawk metadata: {line}")
    metadata[match[1]] = match[2]
if source.name != metadata["id"] + ".wh.cpp":
    raise SystemExit("Mod ID does not match source filename")
version = metadata["version"]
if args.test:
    settings = code.split("// ==WindhawkModSettings==\n/*\n")[1].split("\n*/")[0]
    if any(line and not line.startswith(("- ", "  ")) for line in settings.splitlines()):
        raise SystemExit("Unexpected unindented line in Windhawk settings")
    choices = re.findall(r"^          - (\w+):", settings, re.M)
    targets = code.split("const Target targets[] = ", 1)[1].split(";", 1)[0]
    if not choices or choices != re.findall(r'\{L"(\w+)",', targets):
        raise SystemExit("Replacement dropdown differs from the C++ target table")
defines = out / "mod-defines.h"
defines.write_text(f'#define WH_MOD\n#define WH_MOD_ID L"local@{source.name[:-7]}"\n'
                   f'#define WH_MOD_VERSION L"{version}"\n', encoding="utf-8")

for bits, arch in [("64", "x86_64"), ("32", "i686")]:
    common = [compiler, "-target", arch + "-w64-mingw32", "-std=c++23", "-O2",
              "-DUNICODE", "-D_UNICODE", "-Wall", "-Wextra", "-Werror", "-lgdi32"]
    dll = out / f"modernize-legacy-cursors-{bits}.dll"
    subprocess.run(common + ["-shared", "-include", defines, "-include", "windhawk_api.h",
                             source, engine / bits / "windhawk.lib", "-Wl,--export-all-symbols",
                             "-o", dll], check=True)
    print("Built", dll.name, flush=True)
    if args.test:
        exe = out / f"cursor-test-{bits}.exe"
        subprocess.run(common + ["-static", root / "tools/cursor-test.cpp", "-o", exe], check=True)
        subprocess.run([exe], check=True, timeout=30)
    if args.screenshots and bits == "64":
        capture = out / "cursor-capture.exe"
        subprocess.run(common + ["-static", root / "tools/cursor-capture.cpp", "-lgdiplus", "-o", capture], check=True)
        folder = root / "screenshots"
        folder.mkdir(exist_ok=True)
        subprocess.run([capture], check=True, cwd=folder, timeout=30)
    if args.live or args.visual == bits:
        probe = out / f"cursor-gallery-{bits}.exe"
        subprocess.run(common + ["-static", root / "tools/cursor-gallery.cpp", "-o", probe], check=True)
        if args.live:
            subprocess.run([probe, "--check", *mode], check=True, timeout=30)
if args.visual:
    subprocess.run([out / f"cursor-gallery-{args.visual}.exe", *mode], check=True)
