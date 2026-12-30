#!/bin/zsh
# Build the Mac app, the complete installable skill and a standalone PNG sample.
set -euo pipefail
cd "${0:A:h}/.."
if [[ $# -gt 1 || ( $# -eq 1 && "$1" != --windows ) ]]; then
    print -u2 'Usage: ./Scripts/package-release.zsh [--windows]'
    exit 2
fi
archives=(MilkFrogCursor-macOS.zip)
if [[ "$#" == 1 ]]; then
    ./Windows/build.zsh
    python3 Windows/tools/package.py
    archives+=(MilkFrogCursor-Windows-x64.zip)
fi
./Scripts/package.zsh
stage="$(mktemp -d "$PWD/Build/.tools.XXXXXXXX")"
trap 'rm -rf -- "$stage"' EXIT
skill=.agents/skills/zhuazhua-cursor
python3 "$skill/scripts/paw.py" pack "$skill/assets/example" --out "$stage/Peach-cursors.zip"
python3 - "$skill" "$stage" <<'PY'
from pathlib import Path
import sys, zipfile
skill, work = map(Path,sys.argv[1:])
paths = [
    "SKILL.md", "agents/openai.yaml", "assets/Peach.c",
    "scripts/Proof.m", "scripts/layouts.json", "scripts/paw.py", "scripts/stage.py",
    "references/design.md", "references/integration.md", "references/kit.md", "references/use.md",
    "assets/example/character.json", "assets/example/preview.png",
]
paths += [f"assets/example/{name}.png" for name in "Arrow Text Finger Busy Horizontal Vertical Diagonal Mirror".split()]
with zipfile.ZipFile(work/"zhuazhua-cursor.zip", "x", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for rel in paths:
        f=skill/rel
        if f.resolve() != skill.resolve()/rel or not f.is_file():
            sys.exit(f"Missing or linked skill resource {f}")
        z.write(f,skill.name+"/"+rel)
for name in ("zhuazhua-cursor.zip","Peach-cursors.zip"):
    with zipfile.ZipFile(work/name) as z:
        if z.testzip(): sys.exit("ZIP check failed for "+name)
PY
ditto -x -k "$stage/zhuazhua-cursor.zip" "$stage/unpacked"
kit="$stage/unpacked/zhuazhua-cursor"
python3 "$kit/scripts/paw.py" proof "$kit/assets/example" --out "$stage/proof.png"
cd Build
for asset in zhuazhua-cursor.zip Peach-cursors.zip; do
    mv "$stage/$asset" "$asset"
done
if [[ "$#" == 1 ]]; then
    cp Windows/MilkFrogCursor-Windows-x64.zip .
fi
shasum -a 256 "${archives[@]}" zhuazhua-cursor.zip Peach-cursors.zip > SHA256SUMS.txt
shasum -a 256 -c SHA256SUMS.txt
