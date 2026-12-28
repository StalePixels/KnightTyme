# Knight Tyme Enhancer

A mod for the ZX Spectrum Next of the 1986 Spectrum 128K game Knight Tyme, by David Jones for Mastertronic, with 256-colour pictures, walls for every place, a hardware sprite for Magic Knight and windows that open over the room. The rules, the texts, the tune and the pace are those of the original. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/title.png" width="256" height="192" alt="The title: the name of the game, a space station and Magic Knight in his space suit"> <img src="docs/screenshots/bridge.png" width="256" height="192" alt="The bridge of the USS Pisces, with Gordon and Sarab before a planet and a space station"> <img src="docs/screenshots/starbase.png" width="256" height="192" alt="Magic Knight in the transporter room of a starbase">

Magic Knight is on the starship USS Pisces in the 25th century, and nobody there believes that he exists. He needs an identity card, a crew that does what he says, and a way back to his own time. He has 30 days.

## Get the game

The game is on SPUN, the Next's package manager: [Knight Tyme Enhancer](https://spun.nextbestnetwork.com/catalogue/kwy66m). On a Next with SPUN:

```
.spun get kwy66m
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/kwy66m/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/knight_tyme](https://www.stalepixels.com/dev/spooge/knight_tyme/).

## Start it

You need a ZX Spectrum Next. 1 MB is enough.

Open `KnightTyme.nex` in the NextZXOS Browser. The first run downloads the original tape image through the Next's WiFi and saves it as `K_TYME12.TAP`, beside the NEX. Later runs need no network. You can also put the file there yourself. It must be 119348 bytes with CRC32 `79C80FAC`. The program checks it at each start, and never writes over a file that is on the card.

## Play

| Key | |
|---|---|
| N, M | left, right |
| A | jump, and up in a menu |
| Z | down in a menu |
| SPACE | open the menu of commands, choose a line |
| CAPS SHIFT and SPACE | end the game |

The title has the choice of a Kempston, cursor or Sinclair joystick. To use other keys, open the game options there and redefine the keyboard.

- Everything is done with the menu. It has more commands when you carry the right things or stand in the right place.
- READ the GADGET X to change the options in a game, and to save it or load it. There is one saved game, `KnightTyme.sav` beside the NEX.
- Each room and each command costs strength. A McTablet gives it back. The MIRROR shows how strong you are, and what you carry.
- People get tired and unhappy. EXAMINE and food cheer them up.
- Look at what you wear. The start of the game is a good time for that.
- Talk to Derby IV, in the transputer room.

The planets have the original's stars when the card has `C:/machines/next/128.rom`, which NextZXOS puts there. Without that file the stars are at other places.

PLAYER ATTRIBUTE UPDATE makes Magic Knight plain white, and IGNORE gives him his colours back.

## Build

You need git, GNU make, Python 3.9 or later, and Docker with `z88dk/z88dk:latest`.

```
git submodule update --init
make            build/debug/KnightTyme.nex
make release    build/release/KnightTyme.nex
```

The build does not need the tape. The tools that make the pictures do, in `original/`, and they need Pillow.

`game.cfg` has the settings of the start-up. [docs/map.md](docs/map.md) describes the original, [AGENTS.md](AGENTS.md) this program, and [test/README.md](test/README.md) the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
