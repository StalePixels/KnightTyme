#!/usr/bin/env python3
"""Commands from random states, on the Next and in the original. usage: commands.py [--build DIR] [COUNT]"""
import os
import random
import subprocess
import sys

import next as nxt

sys.path.insert(0, os.path.join(nxt.ROOT, 'test', 'rules'))
import rules  # noqa: E402


def lines(path):
    return [[x for x in c if not x.startswith('window')] for c in rules.lines(path, 'command')]


if __name__ == '__main__':
    args = sys.argv[1:]
    build = 'build/debug'
    if args[:1] == ['--build']:
        build, args = args[1], args[2:]
    count = int(args[0]) if args else 60
    rnd = random.Random('commands')
    path = os.path.join(nxt.OUT, 'commands.cases')
    with open(path, 'w') as f:
        for _ in range(count):
            head, sets = rules.command_case(rnd)
            f.write(f'case {rnd.randint(1, 1 << 30)} {head}\n' + ''.join(s + '\n' for s in sets) + 'go\n')
    log = os.path.join(nxt.OUT, 'commands.orig')
    more = {'KNIGHT_CASES': path, 'KNIGHT_REELS': ''.join(rules.REELS)}
    p = subprocess.Popen([os.path.join(rules.HERE, 'original.sh'), log, '3000', '@' + os.path.join(rules.HERE, 'cases.lua')], env=dict(os.environ, **more))
    nxt.run('commands', build, seconds=20 + count, probe=os.path.join(nxt.HERE, 'commands.lua'), env=more)
    p.wait()
    a, b = lines(log), lines(os.path.join(nxt.OUT, 'commands.out'))
    bad = [i for i in range(count) if i >= len(a) or i >= len(b) or a[i] != b[i]]
    print(f'{count - len(bad)} of {count} commands equal')
    for i in bad[:3]:
        x, y = (v[i] if i < len(v) else [] for v in (a, b))
        k = next((j for j, (p, q) in enumerate(zip(x, y)) if p != q), min(len(x), len(y)))
        print(' command', i, 'line', k, 'after', x[max(0, k - 2):k], '\n  original', x[k:k + 1], '\n  ours    ', y[k:k + 1])
    sys.exit(bool(bad))
