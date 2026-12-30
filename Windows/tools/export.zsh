#!/bin/zsh
set -eu
cd "$(dirname "$0")/../.."
source Scripts/toolchain.zsh
cd Windows
mkdir -p ../Build/Windows art
clang -O2 -isysroot "$sdk" tools/export.c -framework CoreGraphics -framework CoreFoundation -framework ImageIO -o ../Build/Windows/export
../Build/Windows/export
python3 tools/icon.py
