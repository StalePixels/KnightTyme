#!/usr/bin/env python3
"""Runs the game on the Next, started from NextZXOS beside the original.

usage: next.py [--build DIR] [--60] [--seconds N] [--snap T,T...] [--key T TEXT] [--probe FILE] [NAME]

It prints the folder of the run. A probe is a Lua file of pinesy-harness; test/next/knight.lua has
what most probes need. KNIGHT_HARNESS is the folder of pinesy-harness, and PINESY_HARNESS_IMAGES
one for copies of the SD card. Other test programs here use run(). There is no sound.
"""
import argparse
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test')


def run(name, build='build/debug', sixty=False, seconds=30, snaps=(), keys=(), probe=None, env=(), timeout=58, lines=()):
    """Returns the folder of the run and what the harness said."""
    for need in ('KNIGHT_HARNESS', 'PINESY_HARNESS_IMAGES'):
        if need not in os.environ:
            sys.exit(f'{need} is not set')
    os.makedirs(OUT, exist_ok=True)
    scn = os.path.join(OUT, name + '.scn')
    with open(scn, 'w') as f:
        f.write(f'put {ROOT}/{build}/KnightTyme.nex /kt/kt.nex\nput {ROOT}/original/K_TYME12.TAP /kt/K_TYME12.TAP\n')
        if sixty:
            f.write('autostart OUT 9275,5: OUT 9531,5\n')
        f.write('autostart .cd "/kt"\nautostart .nexload kt.nex\nno-network\nmame -nothrottle\n')
        if snaps:
            f.write('snap ' + ' '.join(str(s) for s in snaps) + '\n')
        for t, text in keys:
            f.write(f'key {t} {text}\n')
        f.write(''.join(x + '\n' for x in lines) + f'seconds {seconds}\ntimeout {timeout}\n')
    e = dict(os.environ, PINESY_HARNESS_RUNS=os.path.join(OUT, 'runs'), KNIGHT_MAP=f'{ROOT}/{build}/tmp/KnightTyme.map',
             KNIGHT_OUT=os.path.join(OUT, name + '.out'), KNIGHT_LIB=os.path.join(HERE, 'knight.lua'))
    e.update(dict(env))
    if probe:
        e['PINESY_HARNESS_PROBE'] = os.path.abspath(probe)
    done = subprocess.run([sys.executable, os.path.join(os.environ['KNIGHT_HARNESS'], 'run.py'), scn], env=e, capture_output=True, text=True)
    folder = os.path.join(OUT, 'runs', name)
    folder = os.path.join(folder, sorted(n for n in os.listdir(folder) if n != 'latest')[-1])
    image = os.path.join(folder, 'sd.img')
    if os.path.islink(image) and os.path.exists(image):
        os.remove(os.path.realpath(image))
    return folder, done.stdout + done.stderr


if __name__ == '__main__':
    p = argparse.ArgumentParser(usage=__doc__)
    p.add_argument('name', nargs='?', default='look')
    p.add_argument('--build', default='build/debug')
    p.add_argument('--60', dest='sixty', action='store_true')
    p.add_argument('--seconds', type=float, default=30)
    p.add_argument('--snap', default='')
    p.add_argument('--key', nargs=2, action='append', default=[])
    p.add_argument('--probe')
    a = p.parse_args()
    folder, said = run(a.name, a.build, a.sixty, a.seconds, [s for s in a.snap.split(',') if s], a.key, a.probe)
    print(said[-500:])
    print(folder)
