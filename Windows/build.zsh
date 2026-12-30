#!/bin/zsh
set -eu
cd "$(dirname "$0")"
out="../Build/Windows"
mkdir -p "$out"
target=x86_64-w64-mingw32
"$target-windres" app.rc -O coff -o "$out/art.o"
"$target-g++" -std=c++17 -Wall -Wextra -Wno-missing-field-initializers -Oz -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections -municode -mwindows -static -s -Wl,--gc-sections,--no-insert-timestamp -Wl,--dynamicbase,--nxcompat,--high-entropy-va src/main.cpp "$out/art.o" -lgdiplus -lshlwapi -lshell32 -lcomdlg32 -lole32 -lgdi32 -luser32 -ladvapi32 -ldwmapi -o "$out/ZhuaZhua.exe"
ls -lh "$out/ZhuaZhua.exe"
