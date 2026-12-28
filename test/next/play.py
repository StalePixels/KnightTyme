#!/usr/bin/env python3
"""Walks on the Next as in the original: the same keys, and each step at the same place.

usage: play.py [--build DIR] [COUNT]     COUNT walks of 400 steps
"""
import os
import random
import subprocess
import sys

import next as nxt

sys.path.insert(0, os.path.join(nxt.ROOT, 'test', 'rules'))
import rules  # noqa: E402

if __name__ == '__main__':
    args = sys.argv[1:]
    build = 'build/debug'
    if args[:1] == ['--build']:
        build, args = args[1], args[2:]
    count = int(args[0]) if args else 10
    rnd = random.Random('next')
    path = os.path.join(nxt.OUT, 'play.cases')
    with open(path, 'w') as f:
        for _ in range(count):
            head, sets = rules.walk_case(rnd)
            f.write(f'case 1 {head}\n' + ''.join(s + '\n' for s in sets) + 'go\n')
    log = os.path.join(nxt.OUT, 'play.orig')
    env = dict(os.environ, KNIGHT_CASES=path, KNIGHT_REELS='')
    p = subprocess.Popen([os.path.join(rules.HERE, 'original.sh'), log, '900', '@' + os.path.join(rules.HERE, 'cases.lua')], env=env)
    nxt.run('play', build, seconds=20 + 9 * count, probe=os.path.join(nxt.HERE, 'play.lua'), env={'KNIGHT_CASES': path})
    p.wait()
    a, b = ([[x for x in c if x.startswith('at')] for c in rules.lines(q, 'walk')] for q in (log, os.path.join(nxt.OUT, 'play.out')))
    bad = [i for i in range(count) if i >= len(a) or i >= len(b) or a[i] != b[i]]
    print(f'{count - len(bad)} of {count} walks equal, {sum(map(len, b))} steps')
    for i in bad[:3]:
        x, y = (v[i] if i < len(v) else [] for v in (a, b))
        k = next((j for j, (p, q) in enumerate(zip(x, y)) if p != q), min(len(x), len(y)))
        print(' walk', i, 'step', k, 'original', x[k:k + 1], 'ours', y[k:k + 1])
    sys.exit(bool(bad))
