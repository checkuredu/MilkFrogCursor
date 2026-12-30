"""Package only the compiled Windows application and its notices, offline."""
import hashlib
from pathlib import Path
import struct
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT / "Build" / "Windows"
WINDOWS = ROOT / "Windows"


def digest(data):
    return hashlib.sha256(data).hexdigest()


def main():
    image = (BUILD / "ZhuaZhua.exe").read_bytes()
    if image[:2] != b"MZ":
        raise SystemExit("Build the Windows application first")
    pe, = struct.unpack_from("<I", image, 60)
    if image[pe:pe+6] != b"PE\0\0d\x86":
        raise SystemExit("Expected an x86-64 PE executable")
    credit = (ROOT / "CREDITS.md").read_text(encoding="utf-8")
    credit = credit.replace("](.agents/", "](https://github.com/checkuredu/MilkFrogCursor/tree/v2.1.0/.agents/")
    guide = (WINDOWS / "快速上手.txt").read_text(encoding="utf-8")
    guide += "\n爪爪光标.exe   SHA-256\n" + digest(image) + "\n"
    entries = {
        "爪爪光标.exe": image,
        "快速上手.txt": guide.replace("\n", "\r\n").encode("utf-8-sig"),
        "CREDITS.md": credit.encode("utf-8"),
    }
    target = BUILD / "MilkFrogCursor-Windows-x64.zip"
    with tempfile.TemporaryDirectory(dir=BUILD) as temp:
        tmp = Path(temp) / target.name
        with zipfile.ZipFile(tmp, "x", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
            for name, data in entries.items():
                archive.writestr(name, data)
        with zipfile.ZipFile(tmp) as archive:
            if archive.testzip() or archive.namelist() != list(entries):
                raise SystemExit("Archive check failed")
            for name, data in entries.items():
                if archive.read(name) != data:
                    raise SystemExit("Archive content mismatch")
        tmp.replace(target)
    hashes = digest(target.read_bytes()) + "  " + target.name + "\n" + digest(image) + "  ZhuaZhua.exe\n"
    (BUILD / "SHA256SUMS.txt").write_bytes(hashes.encode("ascii"))
    print(hashes, end="")


if __name__ == "__main__":
    main()
