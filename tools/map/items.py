#!/usr/bin/env python3
"""Writes tools/map/map.json: every item of the original on the tape. usage: items.py

An item has an id, a kind, its pieces in the file, its address and bank when the game runs, and
what check.py needs to decode it. Run it after a change here; check.py proves the result.
"""
import json
import os

import dis
import scene
import tables
import text
from orig import BANK, MAIN, MEM, PLACES, ROOT, at

ITEMS = []


def word(a):
    return MEM[a] | MEM[a + 1] << 8


def item(name, kind, address, length, bank=0, **more):
    if length > 0:
        ITEMS.append(dict(id=name, kind=kind, pieces=[{'file': 1, 'offset': at(address, bank), 'length': length}],
                          address='0x%04X' % address, bank=bank, **more))


def tape():
    offset = 0
    for name, size in (('basic', 492), ('screen', 6912), ('bank3', 16384), ('bank7', 6912), ('bank6', 16384), ('bank4', 16384),
                       ('bank1', 16384), ('main', 39296)):
        for part, n in (('header', 17), ('data', size)):
            around = [{'file': 1, 'offset': offset, 'length': 3}, {'file': 1, 'offset': offset + 3 + n, 'length': 1}]
            ITEMS.append({'id': 'tape/%s_%s_frame' % (name, part), 'kind': 'block', 'pieces': around, 'data': n})
            if part == 'header':
                ITEMS.append({'id': 'tape/%s_header' % name, 'kind': 'header', 'pieces': [{'file': 1, 'offset': offset + 3, 'length': 17}]})
            elif name in ('basic', 'screen'):
                ITEMS.append({'id': 'tape/' + name, 'kind': 'screen' if name == 'screen' else 'basic',
                              'pieces': [{'file': 1, 'offset': offset + 3, 'length': n}]})
            offset += n + 4


def code():
    found, _, _ = dis.trace(dis.ENTRIES)
    runs = []
    for bank, pc in sorted(found):
        n = found[bank, pc][0]
        if runs and runs[-1][0] == bank and runs[-1][2] == pc:
            runs[-1][2] = pc + n
        else:
            runs.append([bank, pc, pc + n])
    for bank, a, b in runs:
        item('code/%d_%04x' % (bank, a), 'code', a, b - a, bank)
    # Reached by a jump that the program writes, or not at all.
    for a, b, why in ((0x72DF, 0x72E9, 'turned block of colours'), (0x73CB, 0x73D5, 'turned block of solid cells'),
                      (0xB73D, 0xB76D, 'what a reel shows next'), (0xB779, 0xB7A9, 'what a reel shows next'),
                      (0x929D, 0x92A5, 'another start of the flight sound'), (0x947D, 0x948B, 'takes an object from the lists')):
        item('code/0_%04x' % a, 'code', a, b - a, 0, note=why)
    for a in (0x7B5D, 0xB619, 0xB68E, 0xB69A, 0xB69E, 0xB6A5, 0xB6B3, 0xB6D3):
        item('code/window_%04x' % a, 'table', a, 1, note='the number of a window, after the call that opens it')


TABLES = (
    ('rows', 0x6680, 0x180, 'the address of each row of the screen'),
    ('orders', 0x7A1F, 8, 'the four commands to a person'), ('help', 0x7ACC, 32, 'the help of each person'),
    ('spells', 0x7C9E, 14, 'the spells'), ('callable', 0x7E1A, 12, 'lines of the window, people that can be called'),
    ('transporters', 0x83DD, 50, 'planet, three digits, room, x, y, 0; 0x63 and ZZZ end it'),
    ('pads', 0x8413, 25, 'room, x from, x to, y: where the transporter takes him'),
    ('reel_digits', 0x8472, 22, 'the digits of the reels'), ('what_text', 0x8AB5, 2, 'the text OBJECT'), ('who_text', 0x8AC8, 4, 'the texts WHO'),
    ('warp_lines', 0x931E, 37, 'lines over the window of the bridge: x and y of both ends'),
    ('menu', 0x967D, 16, 'the line of the menu of each command'), ('commands', 0x968D, 32, 'the commands'),
    ('start_player', 0x96AD, 8, 'x, y, ..'), ('start_lists', 0x96B5, 0x5A, 'what he carries, wears, and what each person holds'),
    ('start_people', 0x970F, 0x30, 'room, x, y'), ('start_things', 0x973F, 0x96, 'room, x, y'), ('exits', 0x97D5, 100, 'the rooms at the left and right'),
    ('jump', 0x9839, 17, 'a pointer, and the rows of each step of a jump'), ('windows', 0x984A, 288, 'x1, x2, y1, y2, frame, its colour, lines of head, colour'),
    ('start_ship', 0x996A, 16, 'the ship, then the player'), ('people', 0x997A, 128, 'strength, happiness, stamina, charisma, ink, picture, flags, caption'),
    ('things', 0x99FA, 400, 'flags and weight, flags, 0, text, mask of cells, solid, ink, picture'),
    ('food', 0x9B8A, 12, 'meals, then the first room, x, y'), ('rooms', 0x9B96, 100, 'the list of each room'),
    ('chart', 0xADF6, 64, 'the planets, 8 x 8'), ('planets', 0xAE36, 100, 'fuel to give, faults after a refit'), ('controls', 0xAE9A, 8, 'the four controls'),
    ('tens', 0xAEA2, 10, '10000 to 1'), ('dangers', 0xAEAC, 100, 'the routine of each room'), ('barrier', 0xB0E6, 8, 'columns that nobody can pass'),
    ('minutes', 0xB10A, 128, 'what a minute does to each person, awake and asleep'), ('control_text', 0xB3A4, 4, 'the control, and its text'),
    ('keys', 0xB4F3, 56, 'the keys, and the letters of the keyboard'), ('pictures', scene.GFX, 380, 'size and data, or OR and AND, of each picture'))


def data():
    for name, a, n, note in TABLES:
        item('table/' + name, 'table', a, n, note=note)
    item('text/help_no', 'text', 0x6AB6, 5, language=6, lines=True)
    item('text/arrived', 'text', 0x6ABB, 9, language=6, lines=True)
    item('font/letters', 'font', 0xB900, 512, count=64)      # characters 32 to 95
    item('font/frames', 'font', 0xBB00, 768, count=96)
    for r in range(scene.ROOM_COUNT):
        a = word(scene.ROOMS + 2 * r)
        if not any(i['id'].startswith('room/') and i['address'] == '0x%04X' % a for i in ITEMS):
            item('room/%02d' % r, 'room', a, scene.room_list(r)[2] - a, room=r)
    a = scene.room_list(18)[2]
    item('room/18_open', 'room', a, word(scene.ROOMS + 38) - a, note='room 18 without its barrier')
    seen = set()                        # the two tables share blocks
    for table, name, n in ((scene.INKS, 'ink', 36), (scene.SOLIDS, 'solid', 19)):
        item('table/' + name + 's', 'table', table, 4 * n, note='width, height - 1, runs')
        for i in range(n):
            a = word(table + 4 * i + 2)
            if a not in seen:
                seen.add(a)
                item('%s/%02x' % (name, i), 'runs', a, scene.runs(table, i)[3] - a, number=i)


def pictures():
    done = set()
    for n, (a, w, h) in tables.pairs().items():
        for part, p in (('', a), ('_and', word(scene.GFX + 4 * n + 2))):
            if p not in done:
                done.add(p)
                item('thing/%02x%s' % (n, part), 'bitmap', p, w * h, width_bytes=w, height=h)
    for f in range(8):
        for part, p in (('', scene.PLAYER), ('_and', scene.PLAYER_AND)):
            item('knight/%d%s' % (f, part), 'bitmap', p + 96 * f, 96, width_bytes=3, height=32)
    for n in range(0x28, 0x5A):
        if word(scene.GFX + 4 * n) >> 8 < 32 and word(scene.GFX + 4 * n + 2):
            try:
                end = scene.unpack(n)[3]
            except AssertionError:
                continue
            a = word(scene.GFX + 4 * n + 2)
            item('scenery/%02x' % n, 'packed', a, end - a, number=n)
    for n in range(0x02, 0x5F):         # pictures that no object has
        o, a = word(scene.GFX + 4 * n), word(scene.GFX + 4 * n + 2)
        if o > 0xC600 and o not in done:
            size = 64 if a - o == 64 else 32
            for part, p in (('', o), ('_and', a)):
                if p not in done:
                    done.add(p)
                    item('thing/%02x%s' % (n, part), 'bitmap', p, size, width_bytes=2, height=size // 2, note='nothing uses it')
    for name, (a, h) in tables.SPACE.items():
        item('space/' + name, 'bitmap', a, 18 * h, 1, width_bytes=18, height=h)
    for n in range(1, 10):
        item('face/%d' % n, 'bitmap', 0x10000 - 240 * n, 240, 1, width_bytes=6, height=40)
    item('table/planet_kinds', 'table', 0xC033, 98, 1, note='the code that makes the view of each planet, from planet 1 on')
    item('table/faces', 'table', 0xCCF3, 49, 1, note='the face of each planet, from planet 1 on')
    item('code/1_c095', 'code', 0xC095, 0xC107 - 0xC095, 1, note='the kinds of planets')
    item('screen/advert', 'screen', 0xC000, 6912, 3)
    item('screen/map', 'screen', 0xE000, 6912, 3)
    item('screen/flash', 'screen', 0xC000, 6912, 7)


def texts():
    for bank in (6, 4):
        a, stop = text.TEXTS[bank]
        while a < stop:
            end = text.read(bank, a)[1]
            item('text/%d_%04x' % (bank, a), 'text', a, end - a, bank, language=bank)
            a = end
        for t, count in ((0, 100), (1, text.LAST - 0x5B - 99)):
            a = text.WORDS[bank][t]
            end = text.nth(bank, a, count)
            item('text/%d_words_%d' % (bank, t), 'words', a, end - a, bank, count=count)


def music():
    b = BANK[4]

    def w(a):
        return b[a - 0xC000] | b[a - 0xBFFF] << 8
    item('code/4_c0b5', 'code', 0xC0B5, 0xC11A - 0xC0B5, 4, note='what the effects do to a note')
    item('code/4_c17e', 'code', 0xC17E, 0xC1EE - 0xC17E, 4, note='the commands in a pattern')
    item('music/effects', 'table', 0xC0AF, 6, 4)
    item('music/commands', 'table', 0xC172, 12, 4)
    item('music/voices', 'table', 0xC20D, 60, 4)
    item('music/pitches', 'table', 0xC249, 142, 4)
    seen = set()
    for v in range(3):
        a = w(0xC20D + 20 * v)
        p = a
        while w(p) != 0xFFFF:
            seen.add(w(p))
            p += 2
        item('music/order_%d' % v, 'order', a, p + 2 - a, 4)
    last = 0
    for a in sorted(seen):
        if a < last:                    # it starts inside another one
            continue
        p = a
        while b[p - 0xC000] != 0xFF:
            c = b[p - 0xC000]
            p += {0x80: 2, 0x81: 2, 0x82: 6, 0x83: 5}.get(c, 3 if c & 0x80 else 2)
        last = p + 1
        item('music/pattern_%04x' % a, 'pattern', a, last - a, 4)
    for name, a in (('keeps', 0xC800), ('refuses', 0xC811)):
        p = a
        while b[p - 0xC000] != 0xFF:
            p += 2
        item('table/' + name, 'table', a, p + 1 - a, 4, note='person, object')
    item('text/4_thanks', 'texts', 0xC832, 0xCA7F - 0xC832, 4, language=4, note='what a person says after a meal')


def main():
    tape()
    code()
    data()
    pictures()
    texts()
    music()
    with open(os.path.join(ROOT, 'tools', 'map', 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(json.dumps(i) for i in sorted(ITEMS, key=lambda i: i['pieces'][0]['offset'])) + '\n]\n')
    print(len(ITEMS), 'items')


if __name__ == '__main__':
    main()
