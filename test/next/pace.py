#!/usr/bin/env python3
"""Measures the speed of the game on the Next. usage: pace.py [--build DIR] [--60] [STEPS]

At 50 Hz each step takes one frame. At 60 Hz it is 50 steps in 60 frames.
"""
import collections
import os
import sys

import next as nxt

if __name__ == '__main__':
    args = sys.argv[1:]
    build, sixty = 'build/debug', '--60' in args
    args = [a for a in args if a != '--60']
    if args[:1] == ['--build']:
        build, args = args[1], args[2:]
    os.environ['KNIGHT_STEPS'] = args[0] if args else '1500'
    name = 'pace60' if sixty else 'pace50'
    nxt.run(name, build, sixty, seconds=60, probe=os.path.join(nxt.HERE, 'pace.lua'))
    rows = [x.split() for x in open(os.path.join(nxt.OUT, name + '.out'))]
    steps = collections.Counter(int(r[1]) for r in rows if r[0] == 'step')
    print('frames for a step:', dict(steps), 'mean %.3f' % (sum(k * v for k, v in steps.items()) / sum(steps.values())))
    print('frames for a room:', [(int(r[1]), int(r[2])) for r in rows if r[0] == 'room'])
    moves = [int(b[4]) - int(a[4]) for a, b in zip([r for r in rows if r[0] == 'at'], [r for r in rows if r[0] == 'at'][1:]) if a[1] == b[1]]
    print('pixels in a step:', dict(collections.Counter(moves)))
