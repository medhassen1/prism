#!/usr/bin/env python3
"""Write a small tileable brick texture as a binary PPM (P6).

Usage: scripts/make_brick.py [out.ppm]   (default scenes/textures/brick.ppm)
The output uses the renderer's gamma 2.0 encoding, so it round-trips through ImageTexture.
"""
import random
import sys

W = H = 64
BRICK_H, BRICK_W, MORTAR = 16, 32, 2


def main(path):
    rnd = random.Random(7)
    rows = []
    for y in range(H):
        row = bytearray()
        course = y // BRICK_H
        offset = (BRICK_W // 2) if course % 2 else 0
        for x in range(W):
            lx = (x + offset) % BRICK_W
            ly = y % BRICK_H
            if ly < MORTAR or lx < MORTAR:
                base = (170, 165, 155)
            else:
                shade = 0.85 + 0.3 * rnd.random()
                base = (int(min(255, 170 * shade)), int(min(255, 70 * shade)), int(min(255, 50 * shade)))
            row += bytes(base)
        rows.append(bytes(row))
    with open(path, "wb") as f:
        f.write(b"P6\n%d %d\n255\n" % (W, H))
        for r in rows:
            f.write(r)


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "scenes/textures/brick.ppm")
