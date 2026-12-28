# Tests

They compare the game with the original, which runs in MAME's 128K Spectrum, and look at the game on an emulated Next. They need the tape in `original/`, a C compiler, Python 3.9 or later, and MAME or Pinesy. No test needs sound.

| Variable | What |
|---|---|
| `PINESY` | the emulator |
| `KNIGHT_ROMS` | the folder of MAME's ROM sets, with `spec128`. Not needed when the emulator has them |
| `KNIGHT_HARNESS` | the folder of pinesy-harness, for the tests in `next/` |
| `PINESY_HARNESS_IMAGES` | a folder for copies of the SD card |

| Test | What it compares |
|---|---|
| `rules/rules.py command` | commands from random states: windows, texts, numbers, choices, and all of the state after it |
| `rules/rules.py tick` | the clock: people, their values, the days |
| `rules/rules.py walk` | walking and jumping through the rooms, each step |
| `next/play.py` | the same walks, on the Next |
| `next/commands.py` | the same commands, on the Next |
| `next/music.py` | all registers of the AY at each tick of the tune |
| `next/beeper.py` | the beeper sounds: changes of the speaker and time |
| `next/pace.py [--60]` | frames for a step and for a new room |
| `next/stars.py` | the view of each planet with its stars, pixel by pixel |
| `next/save.py` | a game that is saved, changed and loaded |
| `next/story.py` | a whole game from the title to the end |

`rules/rules.py` compiles `src/rules/` for the computer with `rules/host.c`. `rules/original.sh` runs Lua in the original, and `next/next.py` runs the game on the Next. Add `--build build/release` to a test in `next/` for the release.

After a change, run the tests of what changed.
