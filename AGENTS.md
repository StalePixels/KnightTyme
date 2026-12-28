# KnightTyme

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/KnightTyme.nex`. `make release` builds `build/release/KnightTyme.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that the tape and the
finished pictures use; `src/spooge.h` has the ones below, and `src/game.h` the rest.

## How the game works

| Path | What it is | Where |
|---|---|---|
| `src/main.c` | start, clock, the player's sprites, beeper, and the ways from one bank to another | main memory |
| `src/keys.c`, `src/music.c` | keys and joysticks, the player of the original's tune. The interrupt runs both | main memory |
| `src/rules/state.c` | the state, a new game, the clock, what all rules use | main memory |
| `src/rules/move.c` | walk, jump, fall, doors, dangers of the rooms | bank 17 |
| `src/rules/command.c`, `people.c`, `ship.c` | the menu and its commands: objects; people and spells; ship, transporter, communicator, tyme machine | bank 17 |
| `src/view/cells.c`, `window.c` | cells, pictures and letters on Layer 2; windows, texts, menus | bank 16 |
| `src/view/room.c`, `space.c`, `title.c` | rooms and the panel; planets, flights, beam, faces; title, keys, full screens, colours | bank 16 |
| `src/load/load.c` | makes the pictures at the start, loads walls and full screens, saves a game | bank 18 |

`src/game.h` has the page plan and all interfaces. `docs/map.md` describes the original. The game fits in 1 MB.

### Rules

- `src/rules/` changes the state and never draws. It asks for what must be seen or heard with the functions of `game.h`. It has no hardware in it and compiles for the computer too.
- `game_t` has the bytes of the original in its order. Tables and texts stay in the original's data: `rd(IN_MAIN, address)`, `rd(IN_4, address)`, `rd(IN_6, address)`. No text of the original is in a source file.
- A command ends with `stop()`, a `longjmp` to `main`, from any depth of far calls. So does a game.
- A comment that starts with `Fault` marks a mistake of the original that is here on purpose.
- The order of windows, texts and choices is part of the rules. After a change in `src/rules/`, run `test/rules/rules.py`.

### Time

The interrupt counts fiftieths of a second, at 60 Hz 50 in 60 pictures. `step_wait` waits for the next one and runs `rules_tick`, the clock of the game. Everything that waits calls it, also the menus. `show_step` is one step of the player. On the ground he goes 2 pixels in 3 steps, and `sprites_move` spreads them.

### Picture

- Layer 2 is 256x192 at pages 18 to 23. The room without windows is at pages 64 to 69, `PAGE_ROOM`. `view_room` draws there, and `room_to_screen` copies all of it by DMA in the vertical blank. `target` says which of the two the drawing functions use.
- Colours: 0 to 127 are for all pictures, 128 to 191 belong to the wall of the area, 192 to 223 to windows, 228 to 243 to the planet in view, and 244 to 255 change all the time. The colours of windows have the priority bit, so windows cover the sprite. The full screens have the second palette of Layer 2.
- The sprite palette has the colours of index 0 to 127 too. Its second palette has the player in white.
- The pictures of rooms are packed on the tape, so `gfx/pictures.json` cannot have them. `data/scenery.z` has their masks in the form of the pages from `PAGE_SCENERY` on, and `scenery_make` puts the original's bits over them. `src/load/scenery.h` has their places, from `tools/map/tables.py`.
- An area has a wall of its own. `load_wall` reads it from the NEX when the area changes, and its colours wait in the tilemap's palette until the room is on the screen.
- MMU0 to MMU2 are windows for data and Layer 2 during play. `rom_in` puts the ROM and the system variables back before a file call. The interrupt puts back the slot that it uses.
- The stars of the planets are bytes of the 128K Spectrum's ROM 0. `rom_load` in `load.c` reads them from `C:/machines/next/128.rom` at the start, or from the Next's ROM 3 when that file cannot be read. None of these bytes may be in the source or the NEX.
- `picture_find` gives the record of a picture in main memory. A bank must not call `pic_get` itself: it maps MMU7.

### Art

`tools/art/` paints everything again: `paint.py` the pictures, with `looks.py` for the materials and `colours.py` for the ramps; `screens.py` the full screens; `walls.py` the walls, which are drawn from nothing. Then `tools/masks.py make`. The PNGs go to `art/`, which git ignores.

`tools/map/tables.py` writes `gfx/pictures.json` and `src/load/scenery.h` from the original's tables. Do not edit those two.

`data/walls.z` and `data/scenery.z` are in the NEX before the data of SPO/OGE. `tools/own.py` joins them, and `load.c` counts back from there.
