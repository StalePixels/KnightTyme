#!/usr/bin/env python3
"""Writes gfx/pictures.json from the original's own tables, and src/load/scenery.h.

The packed pictures of the rooms cannot be in pictures.json. scenery() lists them, in the order
that data/scenery.msk and the pages from PAGE_SCENERY on have them.
"""
import json
import os

import scene
from orig import MEM, PLACES, ROOT

PAGES = {'things': (70, 3), 'space': (73, 7), 'screens': (88, 6)}
PAGE_SCENERY, SCENERY_PAGES = 80, 8

# Pieces of the views of the planets in RAM bank 1: address, rows. All are 18 bytes wide.
SPACE = {'station': (0xE860, 24), 'moon': (0xEA10, 24), 'moons': (0xEBC0, 24), 'starbase': (0xED70, 48),
         'hill': (0xF0D0, 23), 'edge': (0xF280, 23), 'globe': (0xF430, 23), 'dome': (0xF5E0, 23)}


def word(a):
    return MEM[a] | MEM[a + 1] << 8


def pairs():
    """The pictures with an AND mask: {number in the table at 0xC544: (address, bytes, rows)}."""
    out = {2: (2, 16)}          # the pointer of the menus
    for i in range(1, 50):
        out[MEM[scene.OBJECTS + 8 * i + 7]] = (2, 16)
    for i in range(16):
        n = MEM[scene.PEOPLE + 16 + 8 * i + 5]
        if n:
            out[n] = (2, 32)
    return {n: (word(scene.GFX + 4 * n),) + size for n, size in sorted(out.items())}


def scenery():
    """(number, page, offset) of each packed picture. None crosses a page."""
    codes = sorted({i.code for r in range(scene.ROOM_COUNT) for i in scene.room_list(r)[0]
                    if isinstance(i, scene.Item) and i.code != 0xFB}, key=lambda n: -scene.unpack(n)[0] * scene.unpack(n)[1])
    free, out = [8192] * SCENERY_PAGES, []
    for n in codes:
        w, h = scene.unpack(n)[:2]
        p = next(i for i, f in enumerate(free) if f >= w * h * 64)
        out.append((n, PAGE_SCENERY + p, 8192 - free[p]))
        free[p] -= w * h * 64
    return sorted(out)


def region(name, page, bank, first=0xC000, length=None):
    if bank == 'main':
        return {'name': name, 'page': page, 'first': '0x6680', 'pieces': [{'file': 1, 'offset': 80051, 'length': 39296}]}
    offset, size = PLACES[bank]
    return {'name': name, 'page': page, 'first': '0x%04X' % first,
            'pieces': [{'file': 1, 'offset': offset + first - 0xC000, 'length': length or size - first + 0xC000}]}


def picture(name, where, address, width, height, sets, kind='bitmap'):
    out = {'id': name, 'region': where, 'address': '0x%04X' % address, 'kind': kind, 'sets': sets}
    if kind == 'bitmap':
        out.update(width_bytes=width, height=height)
    return out


def tables():
    pics = [picture('thing/%02x' % n, 'main', a, w, h, ['common']) for n, (a, w, h) in pairs().items()]
    pics += [picture('knight/%d' % f, 'main', scene.PLAYER + 96 * f, 3, 32, ['common']) for f in range(4)]
    pics += [picture('face/%d' % n, 'bank1', 0x10000 - 240 * n, 6, 40, ['common']) for n in range(1, 10)]
    pics += [picture('space/' + n, 'bank1', a, 18, h, ['common', 'planet']) for n, (a, h) in SPACE.items()]
    pics += [picture('advert/spellbound', 'advert', 0xC000, 32, 192, ['advert'], 'screen'),
             picture('chart/map', 'chart', 0xE000, 32, 192, ['chart'], 'screen'),
             picture('flash/flash', 'flash', 0xC000, 32, 192, ['flash'], 'screen')]

    def group(name, where, key, parts):
        page, pages = PAGES.get(key, (48, 0))
        return {'name': name, 'region': where, 'page': page, 'pages': pages, 'pictures': parts}
    return {
        'regions': [region('main', 48, 'main'), region('bank1', 53, 1), region('bank4', 55, 4), region('bank6', 57, 6),
                    region('advert', 59, 3, 0xC000, 6912), region('chart', 59, 3, 0xE000, 6912), region('flash', 59, 7)],
        'groups': [group('things', 'main', 'things', ['thing', 'knight']), group('space', 'bank1', 'space', ['face', 'space']),
                   group('talk', 'bank4', '', []), group('texts', 'bank6', '', []),
                   group('advert', 'advert', 'screens', ['advert']), group('chart', 'chart', 'screens', ['chart']),
                   group('flash', 'flash', 'screens', ['flash'])],
        'sets': [{'name': 'common', 'first': 0, 'count': 128}, {'name': 'planet', 'first': 228, 'count': 16},
                 ] + [{'name': 'wall%d' % n, 'first': 128, 'count': 64} for n in range(8)] +
                [{'name': n, 'first': 0, 'count': 192} for n in ('advert', 'chart', 'flash')],
        'pictures': pics, 'data': []}


HEADER = '''/* Written by tools/map/tables.py from the tables of the original. */
#ifndef SCENERY_H
#define SCENERY_H

#define PAGE_SCENERY %d
#define SCENERY_PAGES %d
#define SCENERY_FIRST 0x%02X
#define SCENERY_COUNT %d

/* For each picture from SCENERY_FIRST on: its page, and its offset / 64. 0: no such picture. */
#define SCENERY_PLACES { \\
%s }

#define THING_FIRST_PIC PIC_THING_%s
/* The numbers of the pictures of things and people, in the order of pics.h. */
#define THING_NUMBERS { %s }

#endif
'''


def main():
    t = tables()
    with open(os.path.join(ROOT, 'gfx', 'pictures.json'), 'w') as f:
        f.write('{\n')
        for i, (k, v) in enumerate(t.items()):
            f.write(' "%s": [\n' % k + ',\n'.join('  ' + json.dumps(x) for x in v) + '\n ]' + (',' if i < len(t) - 1 else '') + '\n')
        f.write('}\n')
    places = {n: (p, o) for n, p, o in scenery()}
    first, last = min(places), max(places)
    rows = ['    { %d, %d }' % (places[n][0], places[n][1] // 64) if n in places else '    { 0, 0 }' for n in range(first, last + 1)]
    names = ['%02x' % n for n in pairs()]
    with open(os.path.join(ROOT, 'src', 'load', 'scenery.h'), 'w') as f:
        f.write(HEADER % (PAGE_SCENERY, SCENERY_PAGES, first, last - first + 1, ', \\\n'.join(rows), names[0].upper(), ', '.join('0x' + n for n in names)))
    print(len(t['pictures']), 'pictures,', len(places), 'pictures of rooms, pages', PAGE_SCENERY, 'to', max(p for p, _ in places.values()))


if __name__ == '__main__':
    main()
