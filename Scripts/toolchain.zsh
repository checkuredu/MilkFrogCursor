# Shared by the build, checks and preview generators. SDKROOT may override auto-selection.
sdk="${SDKROOT:-$(xcrun --sdk macosx --show-sdk-path)}"
# Some CLT installations pair a newer beta SDK with an older linker.
if [[ -z ${SDKROOT:-} && "$sdk" = */MacOSX27.0.sdk && -d "${sdk:h}/MacOSX26.5.sdk" ]]; then
    sdk="${sdk:h}/MacOSX26.5.sdk"
fi
common=(-isysroot "$sdk" -mmacosx-version-min=13.0 -Oz -Wall -Wno-deprecated-declarations -Wl,-dead_strip)
cg=(-framework CoreGraphics -framework CoreFoundation -framework ImageIO)
build="$PWD/Build"
mkdir -p "$build"
