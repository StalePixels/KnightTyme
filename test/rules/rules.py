#!/usr/bin/env python3
"""Compares src/rules with the original on MAME's 128K Spectrum.

usage: rules.py [-n COUNT] [-c] [KIND ...]      command, tick, walk
       -c  lists the lines of the rules that no case reached
Each case starts from a new game with some bytes changed by chance. Both programs then get the
same choices or keys. The windows, texts, numbers and answers must come in the same order, and
all of the state must be the same at the end. original.sh says what it needs.
"""
import os
import random
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import scene  # noqa: E402

M = scene.MEM
REELS = ['000'] * 50
for a in range(0x83DD, 0x840D, 8):
    REELS[M[a]] = ''.join(chr(c) for c in M[a + 1:a + 4])
# What the original writes when it draws a room, and the title of the command window.
ROOM_TEXTS = {'c31e', 'c422', 'c35a', 'dfe3', 'dfe6'}


def lines(path, kind):
    """The cases of a log, without what a drawn room writes."""
    out, held = [], None
    with open(path) as f:
        for line in f:
            w = line.split()
            if w[0] == 'case':
                out.append([])
                continue
            if kind == 'walk' and w[0] not in ('at', 'state', 'stop'):
                continue
            if w[0] == 'text' and (w[2] in ROOM_TEXTS or 'e39f' <= w[2] < 'e602' and w[1] == '6'):
                held = None
                continue
            if held:
                out[-1].append(held)
                held = None
            if w[0] == 'window' and w[1] == '1':
                held = 'window 1'
            elif out:
                out[-1].append(' '.join(w))
    return out


def put(r, a, *v):
    r.extend(f'{a + i:x} {b & 255:x}' for i, b in enumerate(v))


def command_case(rnd):
    kind = rnd.random()
    if kind < .45:
        return aimed_case(rnd)
    if kind < .8:
        return rare_case(rnd)
    r = []
    room = rnd.choice([1, 1, 1, 2, 2, 49, 18, 16, 11, 3, 15, 20, 28, 36, 42] + list(range(50)))
    things = rnd.sample([t for t in range(1, 50) if t != 7], 16)
    if rnd.random() < .4:
        things = rnd.sample([1, 2, 3, 4, 5, 6, 8, 10, 12, 13, 18, 19, 20, 27, 29, 44, 47, 48, 49], 14) + things
        things = list(dict.fromkeys(things))
    planet = rnd.choice([21, 21, 21, 5, 13, 27, 28, 32, 37, 41, 46] + list(range(1, 50)))
    planet = planet if planet != 22 else 23
    put(r, 0x5C94, planet, room)
    put(r, 0x61B4, *[rnd.randint(1, 100) for _ in range(5)])
    put(r, 0x61B5, rnd.choice([1, 3, 60, 199, 200]))
    put(r, 0x61B9, rnd.choice([0, 0, 0, 0x80, 0x81, 0x82, 0x84, 0x88, 0x90]))
    put(r, 0x61BC, rnd.choice([100, 100, rnd.randint(4, 100)]), *[rnd.randint(0, 100) for _ in range(3)])
    put(r, 0x61C0, rnd.choice([100, 100, rnd.randint(0, 100)]))
    k = rnd.randint(0, 5)
    put(r, 0x624C, *(things[:k] + [0] * (5 - k)))
    w = rnd.randint(0, 5)
    worn = things[5:5 + w]
    if rnd.random() < .5:
        for t in rnd.sample([3, 12, 1, 27], rnd.randint(1, 3)):
            if t not in things[:k] and t not in worn and len(worn) < 5:
                worn.append(t)
    put(r, 0x6251, *(worn + [0] * (5 - len(worn))))
    for i in range(16):
        if rnd.random() < .5:
            put(r, 0x62A6 + 3 * i, room)
        p = 0x61C4 + 8 * i
        put(r, p, rnd.randint(1, 100), rnd.randint(1, 100))
        if rnd.random() < .5:
            put(r, p + 2, M[scene.PEOPLE + 16 + 8 * i + 2] & 128 | rnd.randint(1, 100))
        if rnd.random() < .3:
            put(r, p + 6, M[scene.PEOPLE + 16 + 8 * i + 6] ^ 128)
        n = rnd.choice([0, 0, 1, 2, 5])
        if n:
            put(r, 0x6256 + 5 * i, *(rnd.sample([t for t in range(1, 50) if t != 7], n) + [0] * (5 - n)))
    if rnd.random() < .4:
        put(r, 0x6256, 6, 0)
    if rnd.random() < .5:
        put(r, 0x6256 + 5 * rnd.choice([2, 3]), *rnd.choice([[8, 4, 0], [44, 0], [44, 0], [8, 4, 44, 0]]))
    x, y = rnd.randint(5, 228), rnd.choice([120, 120, 136, 152])
    zone = {2: (0x58, 0x98, 0x78), 15: (16, 40, 120), 20: (16, 40, 120), 28: (16, 40, 120), 36: (46, 50, 152), 42: (16, 40, 120)}
    if room in zone and rnd.random() < .8:
        x, y = rnd.randrange(*zone[room][:2]), zone[room][2]
    put(r, 0x6244, x, y)
    for i in rnd.sample(range(1, 50), 6):
        put(r, 0x62D6 + 3 * i, room, max(0, (x >> 3) + rnd.randint(-3, 3)), (y >> 3) + 3)
    if rnd.random() < .2:
        for i in (18, 19, 20):
            put(r, 0x62D6 + 3 * i, room)
    put(r, 0x647B, rnd.choice([0, 1, 9, 0x19, 0x1D, 0x1F, 0x0F, 8]))
    put(r, 0x644A, rnd.randint(0, 1))
    put(r, 0x644B, rnd.choice([0, 0, 1, 3]))
    put(r, 0x6490, rnd.choice([0, 0, 1, 6]))
    put(r, 0x648F, rnd.randint(0, 9))
    put(r, 0x9B8A, rnd.randint(1, 3))
    put(r, 0x9B8E, rnd.randint(1, 3))
    return 'command', r


def line_of(command, carried, worn, room, magic, pad=False):
    """The line of a command in the menu."""
    a = b = 0
    for t in carried:
        a |= M[scene.OBJECTS + 8 * t]
        b |= M[scene.OBJECTS + 8 * t + 1]
    there = {5: 1, 6: room == 49, 8: a & 0x20, 9: b & 0xE0, 10: magic, 11: a & 0x40, 12: b & 8 or worn, 13: 0, 14: pad}
    return 4 + sum(bool(v) for k, v in there.items() if k <= command)


def rare_case(rnd):
    """Places in the rules that chance does not find."""
    base = dict(room=rnd.randint(0, 10), planet=30, carried=[], worn=[3], magic=100, who=2, held=[], strength=100, aim='99', extra=[],
                person=(100, 80, 60, 60), flags=0)
    classes = {}
    for t in range(1, 50):
        if t != 7:
            classes.setdefault(M[scene.OBJECTS + 8 * t + 1] >> 5, []).append(t)

    def throw(kind, **more):
        t = rnd.choice(classes[kind])
        return dict(carried=[t], aim=f'{line_of(9, [t], [3], 0, 100)},0,0,0', **more)
    readable = [t for t in range(1, 50) if M[scene.OBJECTS + 8 * t] & 0x20 and t != 7]
    blown = [t for t in range(1, 50) if M[scene.OBJECTS + 8 * t] & 0x40]
    choices = [dict(planet=21, who=rnd.choice([2, 3]), held=[44], aim='5,0,3,0'),
               dict(planet=21, who=2, held=[44], aim='5,0,3,0', extra=[(0x6490, 1)]),
               dict(aim=f'{line_of(10, [], [3], 0, 100)},4,0', extra=[(0x62D6 + 3 * t, None, 5 + t, 22) for t in (18, 19, 20)]),
               dict(carried=[2, 10, 5], aim='4,2,0'), dict(carried=[5, 2, 11, 10], aim='4,2,0'),
               dict(carried=[44], aim='1,0,0'), dict(carried=[10], aim='1,0,0'), dict(carried=[], aim='1'),
               dict(worn=[], aim='99'), dict(worn=[28], carried=[], aim=f'{line_of(12, [], [28], 0, 100)},0'),
               dict(worn=[], carried=[22], aim=f'{line_of(12, [22], [], 0, 100)},1'),
               dict(who=0, held=[34], strength=rnd.choice([5, 15, 16, 17]), aim='2,0,0,0'),
               dict(who=0, held=[21], carried=[21], strength=4, aim='2,0,0,0'),
               dict(carried=[34], person=(rnd.choice([10, 14, 15, 16]), 80, 60, 60), aim='3,0,0,0'),
               dict(aim='0', extra=[(0x6244, 0, 40)]), dict(who=16, aim='2'), dict(who=0, held=[], aim='2,0'),
               dict(room=1, planet=rnd.choice([18, 23, 21, 30, 32, 44, 49]), who=1, aim='-1'),
               dict(room=1, planet=24, who=1, aim='-1,1,0', extra=[(0x6256, 6)]),
               dict(who=0, aim=f'5,0,{rnd.choice([1, 1, 2])},0', person=(100, 80, rnd.choice([10, 29, 30, 60]), 60), flags=rnd.choice([0, 128])),
               dict(who=rnd.choice([0, 2, 5]), aim='5,0,2,0', person=(100, rnd.choice([80, 15]), rnd.choice([10, 60]), 60)),
               dict(who=0, worn=[3, 1], aim='5,0,99,0'), dict(who=2, worn=[28], held=[8, 4], aim='5,0,3,0', extra=[(0x647B, rnd.choice([4, 0]))]),
               dict(who=2, worn=[1], held=[8, 4], aim='5,0,3,0', extra=[(0x647B, rnd.choice([2, 0]))]),
               dict(who=rnd.choice([12]), held=[10], worn=[28], aim='5,0,3,0'),
               dict(aim=f'{line_of(10, [], [3], 0, 100)},3,0', strength=rnd.choice([20, 90])),
               dict(worn=[12], room=6, who=6, aim=f'{line_of(10, [], [12], 0, 100)},5,2,0', person=(rnd.choice([100, 20]), 80, 60, 60)),
               dict(carried=[rnd.choice(blown)], room=rnd.choice([5, 30])), dict(carried=[41]), dict(carried=[6]), dict(carried=[43])]
    choices[-4]['aim'] = f"{line_of(11, choices[-4]['carried'], [3], 0, 100)},0,0"
    for c in choices[-3:]:
        c['aim'] = f"{line_of(8, c['carried'], [3], 0, 100)},0,0"
    t = rnd.choice(readable)
    choices.append(dict(carried=[t], aim=f'{line_of(8, [t], [3], 0, 100)},0,0'))
    none = rnd.choice(classes[0])
    choices.append(dict(carried=[none, classes[2][0]], aim=f'{line_of(9, [none, classes[2][0]], [3], 0, 100)},0,0,0'))
    choices += [throw(k, person=(rnd.choice([100, 10, 5]), 80, 60, 60)) for k in classes if k]
    c = dict(base, **rnd.choice(choices))
    r = []
    put(r, 0x5C94, c['planet'], c['room'])
    put(r, 0x61BC, c['strength'])
    put(r, 0x61C0, c['magic'])
    put(r, 0x624C, *(c['carried'] + [0] * (5 - len(c['carried']))))
    put(r, 0x6251, *(c['worn'] + [0] * (5 - len(c['worn']))))
    for i in range(16):
        put(r, 0x62A6 + 3 * i, c['room'] if i == c['who'] else 40)
    if c['who'] < 16:
        p = 0x61C4 + 8 * c['who']
        a = scene.PEOPLE + 16 + 8 * c['who']
        v = c['person']
        put(r, p, v[0], v[1], M[a + 2] & 128 | v[2], M[a + 3] & 128 | v[3])
        put(r, p + 6, M[a + 6] | c['flags'])
        put(r, 0x6256 + 5 * c['who'], *(c['held'] + [0] * (5 - len(c['held']))))
    for a, *v in c['extra']:
        put(r, a, *[c['room'] if x is None else x for x in v])
    return 'command ' + c['aim'], r


def aimed_case(rnd):
    """One command with what it needs, or almost."""
    r, theme = [], rnd.choice(['ship', 'ship', 'talk', 'help', 'help', 'help', 'order', 'throw', 'give', 'take', 'spell', 'spell', 'beam', 'home'])
    room, planet, carried, worn, magic = rnd.randint(0, 11), rnd.choice([x for x in range(1, 50) if x != 22]), [], [3], rnd.choice([100, 100, 60])
    who, held, stats, flags = rnd.randint(0, 15), [], [rnd.choice([100, 70, rnd.randint(1, 100)]) for _ in range(4)], 0
    if rnd.random() < .15:
        worn = [28]
    if rnd.random() < .1:
        worn.append(27)
    aim = '99'
    if theme in ('ship', 'talk'):
        room, worn = 1, [3]
        if rnd.random() < .08:
            worn.append(27)
        aim = f'-2,99,99,0' if theme == 'ship' else f'-1,{rnd.randint(0, 2)},0'
        put(r, 0x6256, 6, 0)
        put(r, 0x61B5, rnd.choice([200, 200, 100, 5, rnd.randint(1, 200)]))
        put(r, 0x61B9, rnd.choice([0, 0, 0, 0, 0x80, 0x81, 0x82, 0x84, 0x88, 0x90]))
        put(r, 0x646B, rnd.randint(0, 255))
        put(r, 0x6490, rnd.randint(0, 1))
        for i in range(2):
            put(r, 0x61C4 + 8 * i + 6, 0x44 | rnd.choice([0, 0, 128]))
        planet = rnd.choice([5, 6, 7, 8, 9, 14, 23, 27, 28, 49, planet])
        put(r, 0x636C + 2 * planet, rnd.choice([0, 255, 40, 100, 200]))
    elif theme in ('help', 'order'):
        aim = f'5,0,{3 if theme == "help" else rnd.randint(0, 2)},0'
        need = {0: 31, 2: rnd.choice([8, 44]), 3: rnd.choice([8, 44]), 4: 29, 5: 30, 6: 42, 10: 22, 12: 10, 1: 6}.get(who)
        who = rnd.choice([0, 1, 2, 2, 2, 3, 3, 4, 5, 6, 9, 9, 10, 12, who])
        need = {0: 31, 4: 29, 5: 30, 6: 42, 10: 22, 12: 10}.get(who, 1)
        held = rnd.choice([[need], [need], []])
        if who in (2, 3):
            held = rnd.choice([[8, 4], [4, 8], [8], [44], [44], [8, 4, 44], [8, 4, 11, 12, 13]])
            worn = rnd.choice([[3], [3], [28], [1]])
            planet = rnd.choice([21, 21, 21, planet])
        elif who in (0, 1):
            worn = [3]
        elif who != 9:
            worn = rnd.choice([[28], [28], [3]])
        if who == 1:
            put(r, 0x6256, rnd.choice([0, 6]), 0)
        flags = rnd.choice([0, 0, 0, 0, 128])
        put(r, 0x647B, rnd.choice([0, 0, 1, 8, 8, 9, 0x18, 0x19, 0x1E, 6]))
        put(r, 0x644A, rnd.randint(0, 1))
        put(r, 0x6490, rnd.choice([0, 0, 0, 1]))
        if theme == 'help':
            stats = [100, rnd.choice([70, 70, 12]), rnd.choice([60, 60, 60, 8]), rnd.randint(0, 100)]
    elif theme in ('throw', 'give'):
        carried = [rnd.choice([x for x in range(1, 50) if x != 7])]
        if theme == 'throw':
            carried = [rnd.choice([x for x in range(1, 50) if x != 7 and M[scene.OBJECTS + 8 * x + 1] & 0xE0])]
            stats[0] = rnd.choice([5, 10, 60])
            aim = f'{line_of(9, carried, worn, room, magic)},0,0,0'
        else:
            pair = rnd.choice([(0, 10), (1, 6), (12, 10), (who, carried[0]), (who, 47), (who, 48)])
            who, carried = pair[0], [pair[1]]
            aim, held = '3,0,0,0', rnd.choice([[], [11], [11, 12, 13, 14, 16]])
            put(r, 0x9B8A, rnd.randint(1, 3))
            put(r, 0x9B8E, rnd.randint(1, 3))
    elif theme == 'take':
        pair = rnd.choice([(0, 6), (4, 29), (5, 30), (6, 42), (who, rnd.choice([11, 34, 21, 25]))])
        who, held, aim, carried = pair[0], [pair[1]], '2,0,0,0', rnd.choice([[], [11], [11, 12, 13, 14, 16]])
    elif theme == 'spell':
        n = rnd.choice([0, 1, 1, 4, 5, 5, 5])
        room = {0: 18, 4: 49}.get(n, room) if rnd.random() < .8 else room
        worn = rnd.choice([[12], [12], [12], [3]])
        carried = [29] if rnd.random() < .8 else []
        aim = f'{line_of(10, carried, worn, room, magic)},{n},{0 if n not in (2, 5) else 99},0'
        put(r, 0x644B, rnd.choice([0, 0, 1, 2]))
        put(r, 0x648F, rnd.choice([0, 8, 9]))
        for i in range(16):
            put(r, 0x61C4 + 8 * i, *[rnd.choice([100, 100, 60, 60, 60, 20]) for _ in range(2)])
            put(r, 0x61C6 + 8 * i, M[scene.PEOPLE + 18 + 8 * i] & 128 | rnd.choice([60, 60, 20]), rnd.choice([10, 95, 60, 60]))
            if rnd.random() < .2:
                put(r, 0x61CA + 8 * i, M[scene.PEOPLE + 22 + 8 * i] | 128)
    elif theme == 'beam':
        room, planet = 2, rnd.choice([5, 27, 28, 37, 46, 41, planet])
        put(r, 0x6244, 0x70, 0x78)
        put(r, 0x647B, rnd.choice([1, 1, 1, 0]))
        aim = f'{line_of(14, carried, worn, room, magic, True)},0'
    else:
        room, planet = 49, rnd.choice([32, 32, planet])
        put(r, 0x644B, rnd.choice([0, 2, 3]))
        aim = '6'
    put(r, 0x5C94, planet, room)
    put(r, 0x61BC, 100)
    put(r, 0x61C0, magic)
    put(r, 0x624C, *(carried + [0] * (5 - len(carried))))
    put(r, 0x6251, *(worn + [0] * (5 - len(worn))))
    for i in range(16):
        put(r, 0x62A6 + 3 * i, room if i == who and theme not in ('ship', 'talk', 'beam', 'home') else 40)
    if theme not in ('ship', 'talk', 'beam', 'home', 'spell'):
        p = 0x61C4 + 8 * who
        put(r, p, stats[0], stats[1], M[scene.PEOPLE + 16 + 8 * who + 2] & 128 | stats[2], M[scene.PEOPLE + 16 + 8 * who + 3] & 128 | stats[3])
        put(r, p + 6, M[scene.PEOPLE + 16 + 8 * who + 6] | flags)
        put(r, 0x6256 + 5 * who, *(held + [0] * (5 - len(held))))
    return 'command ' + aim, r


def tick_case(rnd):
    r = []
    put(r, 0x6481, rnd.randint(5, 30), rnd.randint(0, 4), rnd.randint(0, 59), rnd.randint(0, 49))
    put(r, 0x5C95, rnd.randint(0, 49))
    put(r, 0x61C0, rnd.randint(0, 100))
    if rnd.random() < .5:
        put(r, 0x6251, 12)
    put(r, 0x644B, rnd.randint(0, 1))
    for i in range(16):
        put(r, 0x61C4 + 8 * i, rnd.randint(0, 100), rnd.randint(30, 100))
        put(r, 0x61C4 + 8 * i + 2, M[scene.PEOPLE + 16 + 8 * i + 2] & 128 | rnd.choice([0, 2, 50, 98, 100]))
        if rnd.random() < .5:
            put(r, 0x62A6 + 3 * i, rnd.choice([99, 18, rnd.randint(0, 49)]), rnd.randint(1, 29))
    return f'tick {rnd.choice([8000, 9000, 3001])}', r


def walk_case(rnd):
    r = []
    put(r, 0x5C95, rnd.randint(0, 49))
    put(r, 0x6244, 8 * rnd.randint(4, 24), 120)
    put(r, 0x6251, 1, 22, 27, 0)
    put(r, 0x624C, 13, 0)
    put(r, 0x6490, 6)
    for i in range(50):
        put(r, 0x62D6 + 3 * i, 99)
    keys = ''.join(rnd.choice(['L', 'R', 'l', 'r', 'U', '.', 'LLL', 'RRR', 'lll', 'rrr', 'LLLLLLLL', 'RRRRRRRR']) for _ in range(30))
    return f'walk {keys}', r


def run(job):
    kind, seed, count = job
    rnd = random.Random(f'{kind}{seed}')
    make = {'command': command_case, 'tick': tick_case, 'walk': walk_case}[kind]
    name = os.path.join(OUT, f'{kind}{seed}')
    with open(name + '.cases', 'w') as f:
        for _ in range(count):
            head, sets = make(rnd)
            f.write(f'case {rnd.randint(1, 1 << 30)} {head}\n' + ''.join(s + '\n' for s in sets) + 'go\n')
    env = dict(os.environ, KNIGHT_CASES=name + '.cases', KNIGHT_REELS=''.join(REELS), KNIGHT_SOLIDS=os.path.join(OUT, 'solids'),
               KNIGHT_TAPE=os.path.join(ROOT, 'original', 'K_TYME12.TAP'))
    said = subprocess.run([os.path.join(HERE, 'original.sh'), name + '.orig', '3000', '@' + os.path.join(HERE, 'cases.lua')],
                          env=env, capture_output=True, text=True).stdout
    with open(name + '.cases') as i, open(name + '.ours', 'w') as o:
        subprocess.run([os.path.join(OUT, 'host')], env=env, stdin=i, stdout=o, check=True)
    theirs, ours = lines(name + '.orig', kind), lines(name + '.ours', kind)
    bad = [n for n in range(count) if n >= len(theirs) or n >= len(ours) or theirs[n] != ours[n]]
    text = f'{kind} {seed}: {count - len(bad)} of {count} equal {said}'
    for n in bad[:3]:
        a, b = (theirs[n] if n < len(theirs) else []), (ours[n] if n < len(ours) else [])
        k = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
        text += f'\n  case {n} line {k}: after {a[max(0, k - 4):k]}'
        x, y = (a[k] if k < len(a) else '-'), (b[k] if k < len(b) else '-')
        if x.startswith('state') and y.startswith('state'):
            text += ' state at ' + ', '.join(f'+{i:x}: {x[6 + 2 * i:8 + 2 * i]} not {y[6 + 2 * i:8 + 2 * i]}'
                                              for i in range(len(x) // 2) if x[6 + 2 * i:8 + 2 * i] != y[6 + 2 * i:8 + 2 * i])[:300]
        else:
            text += f'\n    original {x}\n    ours     {y}'
    return text, not bad


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, 'solids'), 'wb') as f:
        for n in range(50):
            f.write(scene.draw(n, False).solid)
    cover = '-c' in sys.argv
    src = os.path.join(ROOT, 'src')
    parts = [n for n in sorted(os.listdir(os.path.join(src, 'rules'))) if n.endswith('.c')]
    for n in os.listdir(OUT):
        if n.endswith(('.gcda', '.gcno')):
            os.remove(os.path.join(OUT, n))
    subprocess.run(['cc', '-DHOST'] + (['--coverage'] if cover else []) + [ '-O1', '-Wall', '-Wextra', '-I' + src, '-I' + src + '/rules', '-o', os.path.join(OUT, 'host'),
                    os.path.join(HERE, 'host.c')] + [os.path.join(src, 'rules', n) for n in parts], check=True, cwd=OUT)
    args = [a for a in sys.argv[1:] if a != '-c']
    sizes = {'command': 60, 'tick': 4, 'walk': 12}
    if args[:1] == ['-n']:
        sizes = dict.fromkeys(sizes, int(args[1]))
        args = args[2:]
    kinds = args or ['command', 'tick', 'walk']
    jobs = [(k, s, sizes[k]) for k in kinds for s in range(4)]
    with ThreadPoolExecutor(4) as pool:
        results = list(pool.map(run, jobs))
    print('\n'.join(t for t, _ in results))
    if cover:
        # The compiler names its files after the program: host-command.gcda and so on.
        for n in parts:
            subprocess.run(['xcrun', 'llvm-cov', 'gcov', f'host-{n[:-2]}.gcda'], cwd=OUT, capture_output=True)
            with open(os.path.join(OUT, n + '.gcov')) as f:
                for line in f:
                    if line.strip().startswith('#####'):
                        print(n, line.strip()[6:].rstrip())
    sys.exit(not all(ok for _, ok in results))
