#!/usr/bin/env python3
"""Draws the walls of the eight areas, 256 x 136, from nothing: art/wall/, data/walls.z and the
palettes wall0 to wall7. They are dark, so that everything in front of them stands out.

Indexes 128 to 175 are the wall: three ramps of 16, 8 and 24 shades. 176 to 183 are the ends of the
corridors, 184 to 187 the light parts of the floor and 188 to 191 its dark parts.
"""
import math
import os
import random
import zlib

from PIL import Image

import colours as C

W, H = 256, 136
A, B, D = 128, 144, 152         # the ramps


def long_ramp(points, n):
    out = []
    for i in range(n):
        t = i * (len(points) - 1) / (n - 1)
        k = min(int(t), len(points) - 2)
        out.append(tuple(round(a + (b - a) * (t - k)) for a, b in zip(points[k], points[k + 1])))
    return out


class Wall:
    def __init__(self, level=6):
        self.p = [[A + level] * W for _ in range(H)]

    def dot(self, x, y, c):
        if 0 <= y < H:
            self.p[y][x % W] = c

    def box(self, x, y, w, h, c):
        for j in range(y, y + h):
            for i in range(x, x + w):
                self.dot(i, j, c)

    def panel(self, x, y, w, h, base, light=2):
        """A plate with a light edge above and at the left, and a dark one below and at the right."""
        for j in range(h):
            for i in range(w):
                k = base + (1 if j < h // 3 else 0)
                if j == 0 or i == 0:
                    k = base + light
                if j == h - 1 or i == w - 1:
                    k = base - light
                self.dot(x + i, y + j, A + max(0, k))

    def rivet(self, x, y, c=A + 9):
        self.dot(x, y, c)
        self.dot(x + 1, y, A + 5)
        self.dot(x, y + 1, A + 5)
        self.dot(x + 1, y + 1, A + 1)

    def pipe(self, y, r, ramp, top=6):
        for j in range(2 * r):
            k = round(top * math.sin(math.pi * (j + 1) / (2 * r + 1)) * (1.15 - .5 * j / (2 * r)))
            for i in range(W):
                self.dot(i, y + j, ramp + max(0, min(7, k)))

    def disc(self, cx, cy, r, colour):
        for y in range(-r, r + 1):
            for x in range(-r, r + 1):
                d = math.hypot(x, y)
                if d <= r + .3:
                    c = colour(x, y, d)
                    if c is not None:
                        self.dot(cx + x, cy + y, c)


def ship():
    s = Wall(4)
    s.box(0, 0, W, H, A + 3)
    s.pipe(2, 4, B)
    for x in range(20, W, 64):
        s.box(x, 1, 5, 10, B + 2)
        s.box(x, 1, 1, 10, B + 5)
    for x in range(0, W, 64):
        s.panel(x, 14, 63, 44, 5)
        s.panel(x, 59, 31, 40, 5)
        s.panel(x + 32, 59, 31, 40, 4)
        s.panel(x, 104, 63, 32, 4)
        for i, j in ((3, 17), (58, 17), (3, 53), (58, 53), (3, 107), (58, 107), (3, 62), (26, 62), (35, 62), (58, 62)):
            s.rivet(x + i, j)
        for j in range(7):              # a vent
            s.box(x + 38, 72 + 3 * j, 19, 1, A + 1)
            s.box(x + 38, 73 + 3 * j, 19, 1, A + 7)
    s.box(0, 100, W, 3, D + 4)          # the line that leads along the ship
    s.box(0, 100, W, 1, D + 7)
    s.box(0, 102, W, 1, D + 2)
    for x in range(8, W, 64):
        for k in range(3):
            s.box(x + 6 * k, 30, 3, 2, D + 9 + 2 * k)
    return s, [(0, 0, 1), (1, 1, 2), (1, 2, 3), (3, 4, 5)], [(0, 0, 1), (2, 3, 4), (5, 6, 7)], [(1, 0, 1), (4, 1, 1), (6, 3, 1), (2, 5, 3)]


def lifeboat():
    s = Wall()
    for y in range(H):
        for x in range(W):              # padded with buttons
            u, v = (x + y) % 32, (x - y) % 32
            d = min(u, 32 - u, v, 32 - v)
            s.dot(x, y, A + (1 if d == 0 else 3 + min(5, d // 2) - (2 if (x + y) % 32 > 16 and d < 5 else 0)))
    for y in range(0, H, 16):
        for x in range(0, W, 32):
            s.rivet(x + (16 if y // 16 & 1 else 0), y, B + 6)
    s.pipe(0, 5, B)
    s.pipe(126, 5, B, 5)
    return s, [(1, 0, 0), (2, 1, 1), (3, 2, 1), (5, 4, 2)], [(1, 0, 0), (4, 2, 0), (7, 6, 3)], [(1, 1, 1), (6, 6, 6)]


def rocks(seed, size, crack, moss):
    """Stones by the nearest of points that are spread evenly. The wall joins with itself."""
    r = random.Random(seed)
    pts = [(gx * size + r.randrange(size), gy * size * 3 // 4 + r.randrange(size * 3 // 4), r.randrange(3))
           for gx in range(W // size) for gy in range(-1, H * 4 // (3 * size) + 2)]
    s = Wall()
    for y in range(H):
        for x in range(W):
            near = sorted((math.hypot(min(abs(x - a), W - abs(x - a)), (y - b) * 1.35), a, b, k) for a, b, k in pts
                          if abs(y - b) < size * 2)[:2]
            (d0, a, b, k), (d1, _, _, _) = near
            edge = d1 - d0
            dx = (x - a + W // 2) % W - W // 2
            if edge < crack:
                c = A + (0 if edge < crack / 2 else 1)
            else:
                level = 4 + k * .8 - (dx * .5 + (y - b)) * 4.4 / size
                c = A + max(1, min(11, round(level)))
                if moss and y - b < -size * .16 and edge < crack * 3.4:
                    c = B + max(1, min(6, round(level * .62)))
            s.dot(x, y, c)
    return s


def moon():
    return rocks(5, 32, 2.2, True), [(0, 0, 0), (1, 1, 1), (2, 2, 1), (4, 3, 3)], [(0, 1, 0), (1, 3, 1), (3, 5, 1)], [(1, 1, 1), (5, 5, 5)]


def ice():
    s = rocks(11, 32, 1.6, False)
    r = random.Random(3)
    for _ in range(26):                 # crystals
        x, y, h = r.randrange(W), r.randrange(20, H), r.randrange(10, 26)
        for j in range(h):
            w = max(1, round(3 * min(1, j / 6) * (1 if j < h - 3 else .6)))
            for i in range(-w, w + 1):
                s.dot(x + i + j // 5, y + j, B + max(0, min(7, 5 - (i + w) + (2 if i == -w else 0))))
    return s, [(0, 0, 1), (1, 1, 3), (1, 2, 4), (3, 4, 6)], [(0, 1, 3), (2, 4, 6), (6, 7, 7)], [(1, 1, 3), (7, 7, 7)]


def base_one():
    s = Wall(2)
    for row in range(-1, 6):            # plates with six sides
        for col in range(-1, 9):
            cx, cy = col * 32 + 16, row * 28 + 14 + (14 if col & 1 else 0)
            for y in range(-13, 14):
                half = 19 - abs(y) * 9 // 14
                for x in range(-half + 1, half - 1):
                    k = 5 if y < 0 else 4
                    if y == -13 or x == -half + 1:
                        k = 8
                    if y == 13 or x == half - 2:
                        k = 1
                    s.dot(cx + x, cy + y, A + k)
            if (row + col) % 3 == 0:
                s.disc(cx, cy, 5, lambda x, y, d: B + (6 if d > 4 and x + y < 0 else 2 if d > 4 else 4 if d < 2 else 1))
    s.box(0, 0, W, 6, B + 3)
    s.box(0, 0, W, 1, B + 6)
    s.box(0, 6, W, 1, A)
    return s, [(0, 0, 0), (0, 1, 1), (1, 2, 2), (3, 5, 4)], [(0, 1, 1), (1, 4, 4), (5, 7, 6)], [(1, 1, 1), (6, 6, 6)]


def base_two():
    s = Wall(3)
    for x in range(0, W, 32):           # ribs, with doors for cables between them
        for i in range(8):
            s.box(x + i, 0, 1, H, A + (8, 9, 8, 7, 5, 4, 2, 0)[i])
        s.panel(x + 9, 6, 22, 54, 4)
        s.panel(x + 9, 64, 22, 72, 3)
        for j in range(5):
            s.box(x + 13, 14 + 8 * j, 14, 4, A + 1)
            s.box(x + 13, 18 + 8 * j, 14, 1, A + 7)
            s.dot(x + 14 + (j * 5 + x // 32 * 3) % 12, 15 + 8 * j, D + 20)
        for j in range(76, 130, 4):
            for i in range(3):
                s.box(x + 13 + 5 * i, j, 3, 2, A + 1)
    s.pipe(60, 3, B)
    return s, [(0, 0, 1), (1, 0, 2), (2, 1, 3), (4, 3, 5)], [(1, 0, 1), (3, 2, 4), (6, 5, 7)], [(1, 0, 1), (7, 5, 1)]


def outpost():
    s = Wall(2)
    for row in range(9):                # old stones, and signs of the time on some
        for col in range(-1, 5):
            x, y = col * 64 + (32 if row & 1 else 0), row * 16
            s.panel(x, y, 63, 15, 4 + (row * 7 + col * 5) % 3)
            if (row + 2 * col) % 5 == 0:
                s.disc(x + 32, y + 7, 5, lambda i, j, d: B + 2 if d > 3.6 else B + 5 if i == 0 and j <= 0 or j == 0 and i >= 0 else None)
            for k in range(3):
                i = (row * 37 + col * 23 + k * 19) % 56 + 3
                s.box(x + i, y + 3 + (k * 5 + row) % 9, 3, 1, A + 3)
    for x in range(48, W, 128):         # pillars
        for i in range(20):
            k = (2, 5, 7, 8, 9, 9, 8, 7, 7, 6, 6, 5, 5, 4, 4, 3, 3, 2, 1, 0)[i]
            s.box(x + i, 0, 1, H, A + k - (2 if i % 5 == 0 and k > 1 else 0))
        s.box(x - 4, 0, 28, 7, A + 6)
        s.box(x - 4, 0, 28, 1, A + 10)
        s.box(x - 4, 6, 28, 1, A + 1)
    return s, [(0, 0, 0), (2, 1, 1), (3, 2, 1), (5, 5, 3)], [(1, 0, 0), (5, 2, 1), (7, 6, 2)], [(1, 1, 1), (6, 6, 6)]


def tyme():
    s = Wall(3)
    for y in range(H):
        for x in range(W):
            s.dot(x, y, A + 2 + (1 if (x // 8 + y // 8) & 1 else 0))

    def gear(cx, cy, r, teeth, ramp, turn):
        def colour(x, y, d):
            a = math.atan2(y, x) + turn
            rim = r - (0 if math.cos(a * teeth) > 0 else 4)
            if d > rim or d < 3:
                return None
            if r * .32 < d < r - 9 and abs(math.sin(a * 2.5)) > .3:
                return None
            light = -(x + y) / (r * 1.4)
            return ramp + max(0, min(7, round(3 + 2.2 * light + (1.5 if d > rim - 1.5 and light > 0 else 0))))
        s.disc(cx, cy, r, colour)
    gear(34, 44, 33, 16, A + 3, 0)
    gear(92, 86, 36, 18, B, .1)
    gear(152, 38, 34, 16, A + 4, .2)
    gear(208, 92, 38, 20, B, 0)
    gear(248, 30, 22, 11, A + 3, .1)
    gear(24, 112, 24, 12, A + 4, .3)
    gear(150, 116, 22, 11, A + 3, 0)
    return s, [(0, 0, 1), (1, 1, 2), (2, 1, 2), (4, 3, 4)], [(1, 0, 0), (3, 2, 0), (6, 5, 2)], [(1, 1, 1), (6, 6, 6)]


# The ends of a corridor, and the light and the dark parts of the floor.
STEEL, GOLD, PLUM = [(0, 0, 1), (3, 4, 5), (7, 7, 7)], [(7, 7, 4), (6, 4, 0)], [(3, 1, 3), (1, 0, 1)]
FLOORS = [(STEEL, GOLD, PLUM), (STEEL, GOLD, PLUM), ([(0, 1, 0), (1, 4, 1), (5, 7, 2)], [(3, 6, 1), (1, 3, 0)], [(1, 1, 0), (0, 1, 0)]),
          (STEEL, [(5, 7, 6), (1, 5, 4)], [(1, 2, 3), (0, 1, 1)]), (STEEL, [(7, 6, 7), (4, 3, 6)], [(2, 1, 3), (1, 0, 2)]),
          ([(1, 0, 0), (4, 3, 2), (7, 6, 4)], [(6, 5, 3), (4, 2, 1)], [(2, 1, 1), (1, 0, 0)]),
          ([(0, 1, 3), (3, 5, 6), (7, 7, 7)], [(7, 7, 7), (3, 5, 7)], [(1, 2, 4), (0, 1, 3)]), (STEEL, GOLD, PLUM)]


def main():
    raw = b''
    os.makedirs(os.path.join(C.ROOT, 'art', 'wall'), exist_ok=True)
    for n, make in enumerate((ship, lifeboat, moon, base_one, base_two, outpost, ice, tyme)):
        s, a, b, d = make()
        steel, light, dark = FLOORS[n]
        colours = long_ramp(a, 16) + long_ramp(b, 8) + long_ramp(d, 24) + long_ramp(steel, 8) + long_ramp(light, 4) + long_ramp(dark, 4)
        C.write_set('wall%d' % n, colours)
        data = bytes(p for row in s.p for p in row)
        raw += data
        im = Image.frombytes('P', (W, H), data)
        im.putpalette(C.whole({0: C.common(), 128: colours}))
        im.save(os.path.join(C.ROOT, 'art', 'wall', '%d.png' % n))
    with open(os.path.join(C.ROOT, 'data', 'walls.z'), 'wb') as f:
        f.write(zlib.compress(raw, 9))
    print(len(zlib.compress(raw, 9)), 'bytes')


if __name__ == '__main__':
    main()
