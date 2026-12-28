# The original

Knight Tyme for the 128K Spectrum, `K_TYME12.TAP`, 119348 bytes. This is where each thing is, how to decode it, and how the game behaves. `tools/map/map.json` has every item with its place in the file; `tools/map/items.py` writes it, and `tools/map/check.py` decodes it all and lists what is in no item.

Addresses are those of the running game. "Bank 4: 0xC20D" is RAM bank 4 at 0xC000. Numbers of rooms, planets, people and objects count from 0 in the original's tables; objects and planets start at 1.

## The tape

Eight blocks, each with a standard header. There is no protection and nothing is packed on the tape itself. The BASIC program loads the banks in this order and starts at 0x6800.

| Block | Place in the file | In memory |
|---|---|---|
| BASIC | 24:492 | |
| loading screen | 541:6912 | screen |
| bank 3 | 7478:16384 | bank 3 |
| bank 7 | 23887:6912 | bank 7 |
| bank 6 | 30824:16384 | bank 6 |
| bank 4 | 47233:16384 | bank 4 |
| bank 1 | 63642:16384 | bank 1 |
| main | 80051:39296 | 0x6680 to 0xFFFF, the end is bank 0 |

For main memory, offset in the file = 80051 + address - 0x6680.

| Bank | What it has |
|---|---|
| 0 | table and data of the pictures from 0xC544 on, the player at 0xF3F4 |
| 1 | the views of the planets and the faces |
| 3 | two full screens: the Spellbound advert at 0xC000, the star map at 0xE000 |
| 4 | the tune and its player, and long texts |
| 6 | the other texts |
| 7 | the FLASH screen at 0xC000. The game keeps the picture of the room at 0xE000 |

## Pictures

The table at 0xC544 has 4 bytes for each picture.

- **With an AND mask** (objects, people): the address of the OR bytes, then that of the AND bytes. 2 bytes wide, rows from the top. Objects have 16 rows, people 32. Some objects share an AND mask.
- **Packed** (rooms): width and height in cells, then the address. The cells come from left to right and from the top, 8 bytes each. A byte 0x00 or 0xFF has a count after it.

The player is at 0xF3F4 (OR) and 0xF6F4 (AND): 8 pictures of 3 bytes by 32 rows. The four that look to the right have him 0, 2, 4 and 6 pixels to the right of the cell. The four that look left are their mirror images in the other order.

Bank 1 has the pieces of the planet views, 18 bytes wide and stored from 0xE860 to 0xF77D, and nine faces of 6 bytes by 40 rows: face n is at 0x10000 - 240 n.

A view has 144 by 160 pixels, and the bridge shows its lower half in orbit. First come the stars. For planet n they are the bytes of the 128K Spectrum's ROM 0 from n x 256 on, up to a 0: each byte without bit 7 is the x of a star, and the next byte without bit 7, plus 16, is its y. So a byte is the y of one star and the x of the next. Then the code at 0xC033 + 2(n - 1) in bank 1 copies the pieces over them. A copy covers all of its rows. Two pieces are moved 12 bytes to the right, and what does not fit comes at the left edge, a row lower. NextZXOS has this ROM as `C:/machines/next/128.rom`.

The characters 32 to 95 are at 0xB900. The frames of the windows are 96 characters at 0xBB00.

## Rooms

There are 50 rooms. The table at 0x9B96 points to the list of each. An entry of a list starts with a code:

| Code | Bytes | What it is |
|---|---|---|
| below 0xFB | code, ink block, solid block, x, y, turn | a packed picture. Turn has 1 for mirrored, 2 for upside down |
| 0xFB | the same | only the two blocks |
| 0xFC | code, 0, 0, row of pixels, x from, x to | a line across |
| 0xFD | code, 0, 0, x, y, dx, dy | a line of the ROM's DRAW |
| 0xFE | code, 0, 0, x, y, character | one character |
| 0xFF | code, 0, 0, x, y, count, character | a row of a character |

After a 0 come the colour of the room, the colour of the floor and the character of the floor, which is row 23. Room 18 has a second list at 0xA0ED, without the barrier.

The tables of ink blocks (0xA818) and solid blocks (0xA9F9) have width, height less 1, and the address of runs: count, value, with a 0 at the end. A picture or block that is upside down starts one row lower than one that is not.

The solid cells are at 0x5E00, one byte for each cell: 0x80 can be stood on, 0x40 is a wall, 0x10 is a roof, 0x20 keeps its own colour in front of the player. Rows 0 to 5 and row 23 are 0xFE.

| Rooms | Place |
|---|---|
| 0 to 11 | the USS Pisces. 1 is the bridge, 2 the transporter, 11 the airlock |
| 12 to 14 | the lifeboat |
| 15 to 19 | Murphy's moon |
| 20 to 27, 28 to 35 | the two starbases |
| 36 to 41 | Outpost, with the Time Guardians |
| 42 to 45 | Hooper's asteroid |
| 46 to 49 | the tyme machine |

The table at 0x97D5 has the room at the left and at the right of each. 0xFF is no way out. Rooms 11 and 12 are joined until the lifeboat leaves; 11 and 46 are joined when the guardians give the tyme machine.

## State

All of it starts as a copy of tables, and `game_t` in `src/game.h` has the same bytes in the same order.

| Address | From | What |
|---|---|---|
| 0x61B4 | 0x996A | ship: life support, fuel (200 is full), impulse, shields, transputer, faults |
| 0x61BC | 0x9972 | the player: strength, .., magic at 0x61C0 |
| 0x61C4 | 0x997A | 16 people of 8 bytes: strength, happiness, stamina, charisma, ink, picture, flags, caption |
| 0x6244 | 0x96AD | x, y in pixels |
| 0x624C | 0x96B5 | 5 objects carried, 5 worn, then 5 for each person |
| 0x62A6 | 0x970F | room, x, y of each person |
| 0x62D6 | 0x973F | room, x, y of each object. Room 0x63 is nowhere |
| 0x636C | 0xAE36 | for each planet: fuel to give, faults after a refit |

Percentages go from 0 to 100, with a flag in bit 7. In stamina it means "does not walk", in charisma "can help", in the flags "asleep".

An object has 8 bytes at 0x99FA: weight in bits 0 to 3, 0x10 cannot be dropped, 0x20 can be read, 0x40 can be blown, 0x80 breaks; then 0x08 can be worn, and what a throw does in bits 5 to 7; the number of its text; the mask of its cells; their solid byte; its ink; its picture.

## Movement

The player is 16 pixels wide and 32 high. A **step** is one frame.

- On the ground a pass takes 3 steps and moves 2 pixels. Standing takes 2 steps.
- A jump goes up by 7 7 6 6 5 5 4 4 3 3 2 2 1 1 pixels, a step each, and a fall by the same rows in the other order, then 7 for ever. The table is at 0x983B. In the air he goes on in the direction that he had, 2 pixels a step, until a wall stops him.
- A roof in the way ends the jump. He stops to rise at y below 8.
- The floor is tested under x + 4 and the next cell. He lands on the next multiple of 8.
- At x below 3 and from 230 on he leaves the room, and comes in at 228 or 5.
- Each room that is drawn, also after a command, costs 1 strength. At 0 he eats a McTablet if he carries one, and has 25 again. Else he dies.

## Time

The clock runs in the interrupt, also in menus.

- Every 8 frames the next person can take a step of one cell to the left or right, by the day and the number of the person. People in the player's room wait, unless a window is open. Nobody passes the barrier.
- Each minute, the table at 0xB10A changes strength, happiness, stamina and charisma of each person, with other values when asleep. At stamina 0 a person falls asleep, at 100 a person wakes up. When Gordon or Sarab have no happiness left, the game ends.
- Each minute the player gets 10 magic, and 10 more with the talisman on.
- A day is 5 minutes. There are 30 days.

## Commands

The menu has five commands that are always there, then those of a mask of 16 bits: command a person; launch the tyme machine (room 49); -; read; throw; cast a spell (with magic); blow; wear; -; move the starship; use the transporter; communicate. The table at 0x968D has the routines.

- **Pick up**: the first object of the list within 2 cells, at his feet. He can carry an object when the weights with it are less than his strength.
- **Take**: costs 3 happiness, and does not work under 30. The pairs at bank 4: 0xC800 are kept.
- **Give**: gains 4 happiness, and does not work under 25. The pairs at bank 4: 0xC811 are refused. A McTablet gives 25 strength and 20 stamina; each pack has ten meals, then it is back at its first place.
- **Examine**: a person gains 5 happiness.
- **Command**: costs 6 happiness, and gives 7 back when the person listens. The gas mask and the cloak make him unheard. Starfleet wants to see the valid card, the others do not. Machines always listen. Sleep needs stamina under 70, waking 30, going away 20, help 10.
- **Throw**: costs 4 happiness, and by class of the object kills, hurts, breaks it or kills him.
- **Spells**: remove barriers costs 55, consult oracle 30, lightning bolt 65. The others take all of the magic. Calling a person needs all 100, the talisman, and 40 of strength, stamina and happiness.
- **Wear, blow, read, drop**: by the bits of the object. The bomb must not be dropped, and nothing on a transporter pad.

## The story in flags

| Address | Bits |
|---|---|
| 0x647B | 1 the ship had a full refit, 2 and 4 the photos with and without the cloak, 8 Derby IV said hello, 0x10 the card is valid |
| 0x6490 | 1 the lifeboat is away, 2 the guardians gave the tyme machine, 4 their warning |
| 0x644A | 1 the ship was at a starbase |
| 0x644B | 1 the barrier is gone, 2 the tyme machine has its energy |

1. Derby IV puts the blank card in the transputer room. A droid that holds camera and film takes his photo. Blank card, glue and photo together become the valid card.
2. With the card on, Gordon obeys, and flies when he holds the star map. Communicate and refit are on the bridge too.
3. Without a full refit the transporter kills. The coordinates of each planet are in the table at 0x83DD.
4. A droid with the bomb goes to Reef in the lifeboat, when the ship is at Spica. With no such attack, Reef destroys the ship.
5. The three parts of the sundial, in one room, become one with a lightning bolt. It is the way past Outpost.
6. The guardians put the tyme machine at the airlock. A bolt in room 49 gives it energy, and at Gangrole it goes home.

Dangers by room: 16 and 43 kill without the cloak, 17 and 38 without the boots, 37 and 44 without the gas mask, 40 without the sundial.

The score is 1 for each room but the first, 10 for the valid card, 5 for the refit, 6 for the barrier, 10 for the lifeboat, and 5 each for the sundial, the guardians, the energy and the end.

## Flights

The chart at 0xADF6 is 8 by 8 planets, and the ship goes to one of the 8 around it. A flight has 256 steps. Each takes 8 (speed + 1) from a counter of one byte, and each time that it passes 0 the ship uses 1 fuel. After the lifeboat left, pirates end a flight at speed 1 to 4 in its middle. The faults of the last refit end a flight too: 0x10 impulse, 1 star drive, 2 life support, 4 shields, 8 transputer.

A step takes 41400 + 8470 (9 - speed) T-states, with speeds from 0. The planet goes down and comes up in 79 steps of 2 frames.

## Texts

Bank 6 has the texts from 0xC000 on, bank 4 the long ones from 0xCA7F on. A 0 ends a text. Most messages start with a byte for the number of lines, which makes the height of the window.

| Code | What |
|---|---|
| 0x09 | one cell to the right |
| 0x0D, 0x0E | new line, from column 0 or from the edge of the window |
| 0x10 n, 0x11 n | ink n, paper n (n times 8) |
| 0x12, 0x13 | FLASH and BRIGHT change |
| 0x1C, 0x1D | the name of the planet, of the object |
| 0x1E, 0x1F | the longer and the shorter name of the person |
| 0x20 to 0x5A | characters |
| 0x5B to 0xD7 | a word of the dictionary |

The dictionary has 100 words from 0xE77C in bank 6 (0xF6DF in bank 4), and the rest from 0xE9F3 (0xF956). A word can have codes in it. A line ends before a word that does not fit.

A window has 8 bytes at 0x984A: x from, x to, y from, y to, first character of its frame, colour of the frame, lines above the menu, colour inside.

## Sound

The tune is in bank 4, for the AY, 50 ticks a second. Three voices of 20 bytes start at 0xC20D: the list of patterns, and at 14 the volume. A list ends with 0xFFFF and starts again. In a pattern, a note is followed by its length in ticks; 12 is added to the note, and the table at 0xC249 has the periods.

| Byte | What |
|---|---|
| 0x80 n | silence for n ticks |
| 0x81 n | noise for n ticks, volume 12, noise period 20 |
| 0x82 m a b | the next notes jump between two pitches: count modulo m + 1, at a the pitch is b / 2 notes higher |
| 0x83 l h | the next notes start the envelope 11 with this period |
| 0x84 | plain notes |
| 0x85 | the next notes shake by 1 of the period every 4 ticks |
| 0xFF | the end of the pattern |

The effects are beeper loops with a DJNZ for each change of the speaker, 256 times: up at 0x9241, down at 0x9262, down in steps of 3 at 0x926A, noise at 0x9272, and the one of a flight at 0x92A5. The game waits for them.

## Faults

The new game has these too.

- The magic level of a person is the byte with the ink.
- A person who was sent away walks on in room 0x63, and comes out in room 24 or 7.
- A pack of food that is empty in one game starts the next one with what is left.
- The message that a room has no objects never shows.
- A planet with exactly the fuel that is needed says that it has too little.

## Bytes in no item

| Place | What |
|---|---|
| bank 1: 0xC121, 2881 bytes | where the game makes the view of a planet |
| bank 1: 0xCD24 | parts of older texts. No code uses them |
| bank 6: 0xEAA0, bank 4: 0xFA03 and 0xC745 | remains after the dictionaries and the tune |
| 0xC0A5 | the table of names of the author's assembler |
| 0xF9F4, 0xE41E, 0xB8C9, 0xC015 | remains of the development |
| 0x6912, 0x840F, 0x8937, 0x94CE | bytes between routines that no code reaches |
| 0xBE00 | the table for the interrupt, written at the start |
| the others | zeros |
