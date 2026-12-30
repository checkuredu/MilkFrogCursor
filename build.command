#!/bin/zsh
set -euo pipefail
cd "${0:A:h}"
source Scripts/toolchain.zsh
if [[ $# -gt 1 || ( $# -gt 0 && "$1" != --art ) ]]; then
    print -u2 'Usage: ./build.command [--art]'
    exit 2
fi
if [[ "${1:-}" = --art ]]; then
    mkdir -p App.iconset Assets
    xcrun clang "${common[@]}" "${cg[@]}" Tools/Pack.c -o "$build/Pack"
    xcrun clang "${common[@]}" Tools/Icon.c -o "$build/Icon"
    "$build/Pack"
    "$build/Icon"
    xcrun clang "${common[@]}" "${cg[@]}" Tools/Cats.c -o "$build/Cats"
    "$build/Cats"
    xcrun clang "${common[@]}" "${cg[@]}" Tools/Partners.c -o "$build/Partners"
    "$build/Partners"
fi
# Start fresh even if a previous build used different resources.
stage="$(mktemp -d "$build/.stage.XXXXXXXX")"
trap 'rm -rf -- "$stage"' EXIT
app="$stage/爪爪光标.app"
contents="$app/Contents"
mkdir -p "$contents"/{Helpers,MacOS,Resources}
arches=()
for arch in ${=ARCHS:-arm64 x86_64}; do arches+=(-arch "$arch"); done
xcrun clang "${common[@]}" "${arches[@]}" -fobjc-arc -framework Cocoa -framework ImageIO \
    Sources/Main.m Sources/Studio.m -o "$contents/MacOS/FrogCursor"
xcrun clang "${common[@]}" "${arches[@]}" "${cg[@]}" -framework AppKit \
    Sources/Session.c Sources/Visible.m -o "$contents/Helpers/FrogSession"
cp Info.plist "$contents/"
cp Assets/{Arrow,Text,Busy,Diagonal,Horizontal,Finger,Vertical,Together}.png \
    Assets/{Meiji,Dashu,Toon,Photo}{Arrow,Text,Busy,Down,Horizontal,Link,Vertical,Up}.png \
    Assets/{Toon,Photo}{Portrait,Nap}.png Assets/Partner{Text,Wait,Down,Stretch,Link,Climb,Up}.png Assets/Frog.icns "$contents/Resources/"
cp CREDITS.md "$contents/Resources/"
strip -x "$contents/MacOS/FrogCursor" "$contents/Helpers/FrogSession"
codesign --force --sign - --timestamp=none --identifier io.github.checkuredu.MilkFrogCursor.session "$contents/Helpers/FrogSession"
codesign --force --sign - --timestamp=none "$app"
codesign --verify --strict --deep "$app"
plutil -lint "$contents/Info.plist"
target="$build/${app:t}"
if [[ -e "$target" ]]; then
    if [[ ! -x "$target/Contents/MacOS/FrogCursor" || -L "$target" ]]; then
        print -u2 "Unexpected build destination $target"
        exit 1
    fi
    mv "$target" "$stage/previous.app"
fi
mv "$app" "$target"
du -sh "$target"
