#!/usr/bin/env python3
"""Decodes every item of map.json, and lists what is in no item. usage: check.py

Pictures and texts go to build/map/items/. It stops with an error when an item is outside the file,
when two items share a byte, when a stream does not end where its item ends, or when a pointer of a
table leads to no item.
"""
import json
import os
import sys

import scene
import text
from orig import BANK, MEM, OUT, ROOT, TAPE, at, png

FOLDER = os.path.join(OUT, 'items')
errors = []


def word(a):
    return MEM[a] | MEM[a + 1] << 8


def bits(name, rows):
    png(os.path.join(FOLDER, name.replace('/', '_') + '.png'),
        [[(255 * (b >> (7 - i) & 1),) * 3 for b in row for i in range(8)] for row in rows], 2)


def main():
    with open(os.path.join(ROOT, 'tools', 'map', 'map.json')) as f:
        items = json.load(f)
    os.makedirs(FOLDER, exist_ok=True)
    owner = [None] * len(TAPE)
    starts = {}
    texts = open(os.path.join(FOLDER, 'texts.txt'), 'w')
    for i in items:
        name, kind = i['id'], i['kind']
        if 'address' in i:
            starts.setdefault((i['bank'], int(i['address'], 16)), name)
        for p in i['pieces']:
            a, n = p['offset'], p['length']
            if a < 0 or a + n > len(TAPE):
                errors.append(f'{name}: outside the file')
                continue
            for k in range(a, a + n):
                if owner[k]:
                    errors.append(f'{name}: byte {k} is also in {owner[k]}')
                    break
                owner[k] = name
        a, n = i['pieces'][0]['offset'], i['pieces'][0]['length']
        raw = TAPE[a:a + n]
        if kind == 'block':
            body = TAPE[a + 2:a + 3 + i['data'] + 1]
            x = 0
            for b in body:
                x ^= b
            if x or raw[0] | raw[1] << 8 != i['data'] + 2:
                errors.append(f'{name}: not a block of a TAP')
        elif kind == 'bitmap':
            w = i['width_bytes']
            if w * i['height'] != n:
                errors.append(f'{name}: {n} bytes are not {w} x {i["height"]}')
            bits(name, [raw[w * y:w * y + w] for y in range(i['height'])])
        elif kind == 'font':
            bits(name, [bytes(raw[8 * (16 * r + c) + y] if 8 * (16 * r + c) + y < n else 0 for c in range(16))
                        for r in range((i['count'] + 15) // 16) for y in range(8)])
        elif kind == 'packed':
            if scene.unpack(i['number'])[3] != int(i['address'], 16) + n:
                errors.append(f'{name}: it ends at another place')
            bits(name, scene.rows(i['number']))
        elif kind == 'screen':
            bits(name, [raw[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2:][:32] for y in range(192)])
        elif kind == 'room':
            if 'room' in i:
                png(os.path.join(FOLDER, name.replace('/', '_') + '.png'), scene.draw(i['room'], False).rgb())
        elif kind in ('text', 'words'):
            here = int(i['address'], 16) + (1 if i.get('lines') else 0)
            if kind == 'text' and i['bank']:
                said, end = text.read(i['bank'], here)
                texts.write(f'{name} {said}\n')
                if end != int(i['address'], 16) + n:
                    errors.append(f'{name}: it ends at another place')
            elif kind == 'words' and raw.count(0) != i['count']:
                errors.append(f'{name}: {raw.count(0)} words, not {i["count"]}')
    texts.close()
    # The orders of the tune, then the pointers of the tables.
    for i in items:
        if i['kind'] == 'order':
            p = i['pieces'][0]
            for k in range(p['offset'], p['offset'] + p['length'] - 2, 2):
                who = owner[at(TAPE[k] | TAPE[k + 1] << 8, 4)]
                if not who or not who.startswith('music/pattern'):
                    errors.append(f"{i['id']}: a pointer to {who}")
    for t, count, what in ((0x968D, 16, 'code'), (0x7A1F, 4, 'code'), (0x7ACC, 16, 'code'), (0x7C9E, 7, 'code'), (0xAEAC, 50, 'code'),
                           (0xAE9A, 4, 'code'), (scene.ROOMS, 50, 'room')):
        for k in range(count):
            a = word(t + 2 * k)
            who = owner[at(a)] if a >= 0x6680 else None
            if not who or not who.startswith(what) or what == 'room' and (0, a) not in starts:
                errors.append(f'the table at {t:04x}: entry {k} leads to {who}')
    for k in range(50):
        n = MEM[scene.OBJECTS + 8 * k + 7]
        if k and (0, word(scene.GFX + 4 * n)) not in starts:
            errors.append(f'object {k} has no picture')
    kinds = {}
    for i in items:
        kinds[i['kind']] = kinds.get(i['kind'], 0) + sum(p['length'] for p in i['pieces'])
    print(', '.join(f'{k} {v}' for k, v in sorted(kinds.items())))
    for e in errors[:40]:
        print('ERROR', e)
    free, k = [], 0
    while k < len(TAPE):
        if owner[k]:
            k += 1
            continue
        a = k
        while k < len(TAPE) and not owner[k]:
            k += 1
        free.append((a, k - a))
    print('bytes in no item:', sum(n for _, n in free))
    blocks = [(80051, 39296, 0x6680, 0), (7478, 16384, 0xC000, 3), (30824, 16384, 0xC000, 6), (47233, 16384, 0xC000, 4), (63642, 16384, 0xC000, 1)]
    for a, n in free:
        where = next(((s + a - o, b) for o, size, s, b in blocks if o <= a < o + size), None)
        print(f'  {a}:{n}', f'0x{where[0]:04X} bank {where[1]}' if where else '', 'all 0' if not any(TAPE[a:a + n]) else '')
    sys.exit(bool(errors))


if __name__ == '__main__':
    main()
