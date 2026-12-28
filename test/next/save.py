#!/usr/bin/env python3
"""Saves and loads a game on the Next. usage: save.py [--build DIR]"""
import os
import sys

import next as nxt

if __name__ == '__main__':
    build = sys.argv[2] if sys.argv[1:2] == ['--build'] else 'build/debug'
    nxt.run('save', build, seconds=40, probe=os.path.join(nxt.HERE, 'save.lua'))
    said = open(os.path.join(nxt.OUT, 'save.out')).read().split('\n')
    ok = 'fuel 77 thing 9 planet 13' in said
    print('save and load:', 'ok' if ok else said)
    sys.exit(not ok)
