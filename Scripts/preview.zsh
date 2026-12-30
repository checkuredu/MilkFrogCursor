#!/bin/zsh
set -euo pipefail
cd "${0:A:h}/.."
source Scripts/toolchain.zsh
mkdir -p docs
xcrun clang "${common[@]}" -Wno-unused-function -fobjc-arc -framework Foundation -framework CoreText \
    "${cg[@]}" Tools/Preview.m -o "$build/Preview"
"$build/Preview" "$PWD/Assets" "$PWD/docs/gallery.png"
"$build/Preview" "$PWD/Assets" "$PWD/docs/cats.png" --cats
"$build/Preview" "$PWD/Assets" "$PWD/docs/duo.png" --duo
"$build/Preview" "$PWD/Assets" "$PWD/docs/partners.png" --pair
