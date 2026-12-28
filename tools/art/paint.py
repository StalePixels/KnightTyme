#!/usr/bin/env python3
"""Paints the pictures over the original's shapes. usage: paint.py [NAME ...]

It reads the original's pixels from original/ and writes art/. Git has this program and the masks,
never the pictures. LOOKS says which material each part of a picture is made of.
"""
import os
import sys
import zlib

from PIL import Image

import colours as C

sys.path.insert(0, os.path.join(C.ROOT, 'tools', 'map'))
import scene  # noqa: E402
import tables  # noqa: E402
from looks import INKS, LOOKS  # noqa: E402

M = scene.MEM
PNG_COLOURS = C.whole({0: C.common(), 228: C.PLANET})


def bits(rows):
    return [[b >> (7 - i) & 1 for b in row for i in range(8)] for row in rows]


def outside(on):
    """The clear pixels that touch the edge of the picture through other clear pixels."""
    h, w = len(on), len(on[0])
    out = [[False] * w for _ in range(h)]
    todo = [(x, y) for y in range(h) for x in range(w) if (x in (0, w - 1) or y in (0, h - 1)) and not on[y][x]]
    while todo:
        x, y = todo.pop()
        if 0 <= x < w and 0 <= y < h and not on[y][x] and not out[y][x]:
            out[y][x] = True
            todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return out


def paint(on, clear, look, even=False):
    """on: the original's pixels. clear: where what is behind shows. look: see looks.py."""
    h, w = len(on), len(on[0])

    def lit(x, y):
        return 0 <= x < w and 0 <= y < h and on[y][x]

    def shut(x, y):
        return not (0 <= x < w and 0 <= y < h) or clear[y][x]
    out = [[C.CLEAR] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            if clear[y][x]:
                continue
            part = look(x, y) if callable(look) else next(p for p in look if p[0] <= x < p[2] and p[1] <= y < p[3])
            ink, paper, light = part[4], part[5], part[6] if len(part) > 6 else 4.5
            top, bottom = max(0, part[1]), min(h, part[3])
            fall = 1.2 - 2.4 * (y - top) / max(1, bottom - top - 1)
            if on[y][x]:
                level = light + fall
                if not lit(x, y - 1) or not lit(x - 1, y):
                    level += 1.2
                if not lit(x, y + 1) or not lit(x + 1, y):
                    level -= 1.0
                name = ink
            else:
                name, level = paper, 1.6 - y / h if even else 1.3 + fall * .5
                if shut(x - 1, y) or shut(x, y - 1):
                    level = 1
                if shut(x + 1, y) or shut(x, y + 1):
                    level = 0
            out[y][x] = C.shade(name, max(1, level) if on[y][x] else max(0, level))
    return out


def original_look(n):
    """The materials by the colours of the original, for each cell of the picture of a room."""
    item = next(i for r in range(scene.ROOM_COUNT) for i in scene.room_list(r)[0] if isinstance(i, scene.Item) and i.code == n)
    w, _, values, _ = scene.runs(scene.INKS, item.ink)
    _, high = scene.unpack(n)[:2]

    def part(x, y):
        at = (y >> 3) * w + (x >> 3)
        v = values[at] if x >> 3 < w and at < len(values) else 0x47
        ink = v & 7 or v >> 3 & 7
        return 0, 0, 999, high * 8, INKS[ink], 'blue' if ink != 2 else 'red', 4.8
    return part


def save(name, pixels):
    path = os.path.join(C.ROOT, 'art', name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im = Image.new('P', (len(pixels[0]), len(pixels)))
    im.putpalette(PNG_COLOURS)
    im.putdata([p for row in pixels for p in row])
    im.save(path)


def look_of(name):
    look = LOOKS.get(name) or LOOKS.get(name.split('/')[0] + '/*') or [('grey', 'grey')]
    return [p if len(p) > 3 else (-1, -1, 999, 999) + tuple(p) for p in look]


def scenery_masks():
    """data/scenery.z: the pages of the pictures of rooms, each pixel XOR the original's."""
    pages = bytearray(b'\0' * 8192 * tables.SCENERY_PAGES)
    for n, page, off in tables.scenery():
        im = Image.open(os.path.join(C.ROOT, 'art', 'scenery', '%02x.png' % n))
        at = (page - tables.PAGE_SCENERY) * 8192 + off
        for p, b in zip(im.getdata(), [b for row in bits(scene.rows(n)) for b in row]):
            pages[at] = p ^ (255 if b else 0)
            at += 1
    with open(os.path.join(C.ROOT, 'data', 'scenery.z'), 'wb') as f:
        f.write(zlib.compress(bytes(pages), 9))


def main():
    wanted = sys.argv[1:]

    def want(name):
        return not wanted or any(name.startswith(n) for n in wanted)
    C.write_set('common', C.common())
    C.write_set('planet', C.PLANET)
    for n, (_, w, h) in tables.pairs().items():
        name = 'thing/%02x' % n
        if want(name):
            a, o = scene.sprite(n, w, h // 8)
            a, o = bits(a), bits(o)
            if n == 2:                  # the pointer is on the paper of a window
                a = [[1 - x for x in row] for row in o]
            save(name, paint(o, [[bool(x and not y) for x, y in zip(p, q)] for p, q in zip(a, o)], look_of(name)))
    for f in range(4):
        name = 'knight/%d' % f
        if want(name):
            at = scene.PLAYER + 96 * f, scene.PLAYER_AND + 96 * f
            o, a = (bits([M[p + 3 * y:p + 3 * y + 3] for y in range(32)]) for p in at)
            look = [(p[0] + 2 * f, p[1], p[2] + 2 * f) + tuple(p[3:]) for p in look_of('knight/*')]
            save(name, paint(o, [[bool(x and not y) for x, y in zip(p, q)] for p, q in zip(a, o)], look))
    bank = scene.BANK[1]
    for n in range(1, 10):
        name = 'face/%d' % n
        if want(name):
            at = 0x4000 - 240 * n
            on = bits([bank[at + 6 * y:at + 6 * y + 6] for y in range(40)])
            save(name, paint(on, [[False] * 48] * 40, look_of(name), True))
    for part, (a, h) in tables.SPACE.items():
        name = 'space/' + part
        if want(name):
            on = bits([bank[a - 0xC000 + 18 * y:a - 0xC000 + 18 * y + 18] for y in range(h)])
            save(name, planet(on, part) if part in PLANETS else paint(on, outside(on), look_of(name)))
    for n, _, _ in tables.scenery():
        name = 'scenery/%02x' % n
        if want(name):
            on = bits(scene.rows(n))
            save(name, paint(on, outside(on), look_of(name) if name in LOOKS else original_look(n)))
    if want('scenery'):
        scenery_masks()


PLANETS = ('hill', 'edge', 'globe', 'dome')


def planet(on, part):
    """The ground of a planet has the light on its upper edge. Its colours belong to the planet in view."""
    h, w = len(on), len(on[0])
    clear = outside(on)
    out = [[C.CLEAR] * w for _ in range(h)]
    for x in range(w):
        top = next((y for y in range(h) if not clear[y][x]), h)
        for y in range(top, h):
            if clear[y][x]:
                continue
            deep = y - top
            if on[y][x]:
                level = 7 - min(5, deep // 2)
                out[y][x] = 228 + level
            else:
                out[y][x] = 236 + max(0, 5 - deep // 3)
    return out


if __name__ == '__main__':
    main()
