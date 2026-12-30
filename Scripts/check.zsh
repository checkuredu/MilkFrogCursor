#!/bin/zsh
set -euo pipefail
cd "${0:A:h}/.."
source Scripts/toolchain.zsh
if [[ $# -gt 1 || ( $# -gt 0 && "$1" != --live ) ]]; then
    print -u2 'Usage: ./Scripts/check.zsh [--live]'
    exit 2
fi
app="$build/小奶蛙光标.app"
assets="$app/Contents/Resources"
helper="$app/Contents/Helpers/FrogSession"
codesign --verify --strict --deep "$app"
for binary in "$app/Contents/MacOS/FrogCursor" "$helper"; do
    lipo -archs "$binary"
done
imports="$(mktemp -d "$build/.imports.XXXXXXXX")"
trap 'rm -rf -- "$imports"' EXIT
cp "$assets/ToonArrow.png" "$imports/role-6.png"
xcrun clang "${common[@]}" -Wno-unused-function "${cg[@]}" Checks/ArtworkTest.c -o "$build/ArtworkTest"
"$build/ArtworkTest" "$assets" "$imports"
if [[ "${1:-}" = --live ]]; then
    print '即将临时替换光标，测试结束后还原。'
    xcrun clang "${common[@]}" -Wno-unused-function "${cg[@]}" -framework Cocoa -fobjc-arc Checks/SessionTest.m -o "$build/SessionTest"
    "$build/SessionTest" "$helper" "$assets" "$imports"
fi
