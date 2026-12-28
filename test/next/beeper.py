#!/usr/bin/env python3
"""Compares the beeper sounds with the original's: the number of changes of the speaker, the whole
time, and the time between two changes. usage: beeper.py [--build DIR]"""
import os
import subprocess
import sys

import next as nxt

if __name__ == '__main__':
    build = sys.argv[2] if sys.argv[1:2] == ['--build'] else 'build/debug'
    log = os.path.join(nxt.OUT, 'beeper.orig')
    here = os.path.join(nxt.ROOT, 'test', 'rules')
    p = subprocess.Popen([os.path.join(here, 'original.sh'), log, '30', '@' + os.path.join(here, 'beeper.lua')])
    nxt.run('beeper', build, seconds=20, probe=os.path.join(nxt.HERE, 'beeper.lua'))
    p.wait()
    bad = 0
    for x, y in zip(open(log), open(os.path.join(nxt.OUT, 'beeper.out'))):
        (name, *a), (_, *b) = x.split(), y.split()
        a, b = [float(v) for v in a], [float(v) for v in b]
        k = min(len(a), len(b)) - 1
        da, db = ([v[i + 1] - v[i] for i in range(k)] for v in (a, b))
        ta, tb = a[-1] - a[0], b[-1] - b[0]
        off = sorted(abs(p - q) / p for p, q in zip(da, db))
        ok = len(a) == len(b) and abs(tb / ta - 1) < .04
        bad += not ok
        print(f'{name:7} changes {len(a)} {len(b)}  time {ta * 1000:.1f} {tb * 1000:.1f} ms  middle error {off[k // 2] * 100:.1f}%', 'ok' if ok else 'DIFFERENT')
    sys.exit(bool(bad))
