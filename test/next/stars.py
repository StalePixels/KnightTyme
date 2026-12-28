#!/usr/bin/env python3
"""Compares the view of each planet with the original's. usage: stars.py [--build DIR]

Each pixel that is set in the original has a colour, and each star is at a pixel that is set.
"""
import os
import subprocess
import sys

import next as nxt

STARS = {1, 252, 253, 254, 255}         # the colours of stars. The ground of a planet has others

if __name__ == '__main__':
    build = sys.argv[2] if sys.argv[1:2] == ['--build'] else 'build/debug'
    here = os.path.join(nxt.ROOT, 'test', 'rules')
    log = os.path.join(nxt.OUT, 'stars.orig')
    os.makedirs(nxt.OUT, exist_ok=True)
    p = subprocess.Popen([os.path.join(here, 'original.sh'), log, '60', '@' + os.path.join(here, 'stars.lua')])
    nxt.run('stars', build, seconds=60, probe=os.path.join(nxt.HERE, 'stars.lua'))
    p.wait()
    a = open(log + '.views', 'rb').read()
    b = open(os.path.join(nxt.OUT, 'stars.out.views'), 'rb').read()
    bad, stars = [], 0
    for n in range(49):
        x, y = a[2880 * n:2880 * n + 2880], b[23040 * n:23040 * n + 23040]
        on = [x[k >> 3] >> (7 - (k & 7)) & 1 for k in range(8 * len(x))]
        missing = sum(1 for p, q in zip(on, y) if p and not q)
        extra = sum(1 for p, q in zip(on, y) if not p and q in STARS)
        stars += sum(1 for q in y if q in STARS)
        if missing or extra or len(y) != 23040 or len(x) != 2880:
            bad.append((n + 1, missing, extra))
    print(f'{49 - len(bad)} of 49 planets equal, {stars} stars', bad[:8])
    sys.exit(bool(bad))
