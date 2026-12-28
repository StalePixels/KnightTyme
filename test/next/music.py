#!/usr/bin/env python3
"""Compares the tune with the original's: all registers of the AY at each tick.

usage: music.py [--build DIR] [TICKS]      50 ticks are a second
"""
import os
import subprocess
import sys

import next as nxt

if __name__ == '__main__':
    args = sys.argv[1:]
    build = 'build/debug'
    if args[:1] == ['--build']:
        build, args = args[1], args[2:]
    ticks = args[0] if args else '4000'
    os.environ['KNIGHT_TICKS'] = ticks
    log = os.path.join(nxt.OUT, 'music.orig')
    here = os.path.join(nxt.ROOT, 'test', 'rules')
    said = subprocess.Popen([os.path.join(here, 'original.sh'), log, '200', '@' + os.path.join(here, 'music.lua')])
    nxt.run('music', build, seconds=int(ticks) / 50 + 30, probe=os.path.join(nxt.HERE, 'music.lua'))
    said.wait()
    a, b = ([x.split() for x in open(p)] for p in (log, os.path.join(nxt.OUT, 'music.out')))
    # Each side can have started one tick before the other: find the first tick with a note.
    first = [next(i for i, x in enumerate(v) if x[0] != v[0][0]) for v in (a, b)]
    n = min(len(a) - first[0], len(b) - first[1])
    base = int(a[first[0]][1]) - int(b[first[1]][1])
    bad = [i for i in range(n) if a[first[0] + i][0] != b[first[1] + i][0] or int(a[first[0] + i][1]) - int(b[first[1] + i][1]) != base]
    print(f'{n} ticks, {len(bad)} different')
    for i in bad[:4]:
        print(i, 'original', *a[first[0] + i], ' ours', *b[first[1] + i])
    sys.exit(bool(bad) or n < int(ticks) // 2)
