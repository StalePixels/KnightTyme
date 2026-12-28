#!/usr/bin/env python3
"""Plays a whole game on the Next, from the title to the end. usage: story.py [--build DIR] [--shots]

--shots keeps snapshots in the folder of the run, which it prints.
"""
import os
import sys

import next as nxt

if __name__ == '__main__':
    args = sys.argv[1:]
    build = args[args.index('--build') + 1] if '--build' in args else 'build/debug'
    folder, _ = nxt.run('story', build, seconds=240, timeout=600, probe=os.path.join(nxt.HERE, 'story.lua'),
                        env={'KNIGHT_SHOTS': '1'} if '--shots' in args else {})
    said = open(os.path.join(nxt.OUT, 'story.out')).read()
    print(said)
    if '--shots' in args:
        print(folder)
    ok = 'end cba8' in said and 'FAILED' not in said
    print('the story:', 'complete' if ok else 'NOT COMPLETE')
    sys.exit(not ok)
