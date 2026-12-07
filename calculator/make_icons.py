"""Draw the ChemLink calculator icons (92x64 RGB PNG): beaker with two electrodes."""
import struct, zlib, sys
from pathlib import Path
W, H = 92, 64
def png(pixels, path):
    raw = b"".join(b"\0" + bytes(c for px in row for c in px) for row in pixels)
    def chunk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xffffffff)
    Path(path).write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 2, 0, 0, 0))
                           + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))
def draw(bg, glass, liquid, rod, mark):
    p = [[bg] * W for _ in range(H)]
    def rect(x0, y0, x1, y1, c):
        for y in range(max(0, y0), min(H, y1 + 1)):
            for x in range(max(0, x0), min(W, x1 + 1)): p[y][x] = c
    rect(22, 34, 69, 56, liquid)                      # electrolyte
    rect(20, 14, 21, 58, glass); rect(70, 14, 71, 58, glass); rect(20, 57, 71, 58, glass)  # beaker
    rect(32, 8, 36, 50, rod); rect(55, 8, 59, 50, rod)  # electrodes
    rect(32, 4, 59, 5, rod); rect(45, 1, 46, 5, rod)    # wire
    rect(26, 7, 30, 7, mark)                           # minus at cathode
    rect(61, 7, 65, 7, mark); rect(63, 5, 63, 9, mark) # plus at anode
    for x, y in ((40, 44), (44, 40), (49, 46), (42, 50), (51, 38)):  # bubbles
        rect(x, y, x + 1, y + 1, bg)
    return p
png(draw((255, 255, 255), (60, 60, 60), (90, 160, 230), (40, 40, 40), (200, 30, 30)), sys.argv[1])
png(draw((255, 220, 120), (40, 40, 40), (40, 110, 210), (20, 20, 20), (180, 0, 0)), sys.argv[2])
print("icons written")
