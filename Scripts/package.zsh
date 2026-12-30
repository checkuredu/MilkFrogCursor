#!/bin/zsh
set -euo pipefail
cd "${0:A:h}/.."
export ARCHS="arm64 x86_64"
./build.command
./Scripts/check.zsh
build="$PWD/Build"
stage="$(mktemp -d "$build/.release.XXXXXXXX")"
trap 'rm -rf -- "$stage"' EXIT
payload="$stage/小奶蛙光标"
app="小奶蛙光标.app"
mkdir -p "$payload"
for exe in MacOS/FrogCursor Helpers/FrogSession; do
    lipo "$build/$app/Contents/$exe" -verify_arch arm64 x86_64
done
ditto --norsrc --noextattr "$build/$app" "$payload/$app"
cp 使用说明.txt CREDITS.md "$payload/"
zip=MilkFrogCursor-macOS.zip
# Set the ZIP UTF-8 flag for Chinese filenames and preserve executable modes.
/usr/bin/python3 -m zipfile -c "$stage/$zip" "$payload"
ditto -x -k "$stage/$zip" "$stage/expanded"
codesign --verify --strict --deep "$stage/expanded/小奶蛙光标/$app"
mv "$stage/$zip" "$build/$zip"
cd "$build"
shasum -a 256 "$zip" > SHA256SUMS.txt
shasum -a 256 -c SHA256SUMS.txt
