"""Repack PNG chunks from the existing .icns into an .ico without transcoding."""
from pathlib import Path
from struct import pack, unpack_from
raw = Path('../Assets/Frog.icns').read_bytes()
images = {}
i = 8
while i < len(raw):
    n, = unpack_from('>I', raw, i+4)
    assert n >= 8 and i+n <= len(raw)
    chunk = raw[i+8:i+n]
    i += n
    if chunk.startswith(b'\x89PNG\r\n\x1a\n'):
        w, h = unpack_from('>II', chunk, 16)
        if w == h and w <= 256:
            images[w] = chunk
assert 32 in images and 256 in images
data = b''
header = pack('<HHH', 0, 1, len(images))
for side, png in sorted(images.items()):
    header += pack('<BBBBHHII', side % 256, side % 256, 0, 0, 1, 32,
                   len(png), 6 + 16*len(images) + len(data))
    data += png
Path('art/app.ico').write_bytes(header + data)
