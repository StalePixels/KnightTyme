/* What the parts of the game share: the page plan, the state, the interfaces. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>

#ifdef HOST
#define FASTCALL
#else
#define FASTCALL __z88dk_fastcall
#endif

/* --- pages ------------------------------------------------------------------
 *
 * 18 to 23  Layer 2
 * 24 to 27, 31  the wall of the area
 * 32, 33    bank 16, view: windows, texts, rooms, sprites
 * 34, 35    bank 17, rules: the player, people, commands
 * 36, 37    bank 18, load: makes the pictures
 * 61 to 63  the view of a planet, 144 x 160
 * 48 to 52  the original's memory from 0x6680 on
 * 53 to 58  its RAM banks 1, 4 and 6
 * 64 to 69  the room without windows, as Layer 2 has it
 * 70 to 93  finished pictures: gfx/pictures.json and load/scenery.h
 * 94, 95    the start of a 128K Spectrum's ROM 0: stars
 *
 * The full screens share pages 59 to 61 and 88 to 93. */
#define BANK_VIEW   16
#define BANK_RULES  17
#define BANK_LOAD   18
#define PAGE_SCREEN 88          /* a full screen */
#define PAGE_SHOWN  18
#define PAGE_ROOM   64
#define PAGE_WALL   24          /* 24 to 27, then PAGE_WALL_END */
#define PAGE_WALL_END 31
#define PAGE_VIEW   61
#define PAGE_MAIN   48
#define PAGE_BANK1  53
#define PAGE_BANK4  55
#define PAGE_BANK6  57
#define PAGE_ROM    94

/* --- the original's data ----------------------------------------------------
 *
 * A place in it is an address of the original with a bank: T6(0xC123) and
 * T4(0xC123) are texts, MAIN(0x9839) is the rest. rd and wr reach one byte. */
#define IN_MAIN 0
#define IN_1    1
#define IN_4    4
#define IN_6    6
#define IN_ROM  8               /* 0x0000 to 0x31FF of the 128K Spectrum's ROM 0 */

uint8_t rd(uint8_t bank, uint16_t a);
void wr(uint8_t bank, uint16_t a, uint8_t v);

/* --- the state --------------------------------------------------------------
 *
 * `game` has the original's bytes from 0x61B4 to 0x63CF, in its order: they
 * start as copies of its tables. The file of a saved game is `game` and `more`. */
#define THINGS  50
#define PEOPLE  16
#define ROOMS   50
#define HANDS   5

typedef struct { uint8_t room, x, y; } place_t;

/* A percentage in a person's record has a flag in bit 7. */
#define PERCENT 0x7F
typedef struct {
    uint8_t strength;
    uint8_t happiness;
    uint8_t stamina;        /* bit 7: stays where they are */
    uint8_t charisma;       /* bit 7: can help */
    uint8_t ink;            /* the original shows it as the magic level */
    uint8_t picture;        /* 0: none */
    uint8_t flags;          /* PERSON_* and a caption in bits 0 and 1 */
    uint8_t caption;
} person_t;
#define PERSON_ASLEEP 0x80
#define PERSON_FIXED  0x40
#define PERSON_BOSS   0x03  /* 0: Starfleet, obeys who has the card. 2: a machine */

typedef struct {
    uint8_t life, fuel, impulse, shields, transputer;
    uint8_t faults;         /* SHIP_*; bit 7: overhauled */
    uint8_t unused1[2];
    person_t me;            /* strength is his strength; ink is his magic */
    person_t people[PEOPLE];
    uint8_t x, y;           /* pixels */
    uint8_t unused2[2];
    int8_t dx, dy;
    uint8_t ink, unused3;
    uint8_t carried[HANDS], worn[HANDS];
    uint8_t held[PEOPLE][HANDS];
    place_t person_at[PEOPLE];
    place_t thing_at[THINGS];
    uint8_t planet_info[ROOMS][2];  /* fuel to give; what an overhaul leaves broken */
} game_t;

typedef struct {
    uint8_t planet, room;
    uint8_t in_play;        /* a game is on: it can be saved */
    uint8_t in_window;      /* a window is open since the room was drawn */
    uint8_t facing;         /* 1: left */
    uint8_t blocked;        /* HIT_* of the last test */
    uint8_t edge;           /* the room has no way out on this side: HIT_* */
    uint8_t score;          /* percent, from single deeds */
    uint8_t escaped;        /* the ship was at a starbase: Derby IV gives no more help */
    uint8_t doors;          /* DOOR_* */
    uint8_t help;           /* HELP_*  */
    uint8_t deeds;          /* DEED_* */
    uint8_t days, fifths, seconds, ticks;
    uint8_t walker;         /* the last person who took a step */
    uint8_t oracle;
    uint8_t been[ROOMS];
    uint8_t exits[ROOMS][2];
    uint8_t meals[3];       /* of the three packs of food */
    uint8_t burn;           /* of the next measure of fuel */
    uint8_t steps;          /* counts frames, for what looks like chance */
} more_t;

extern game_t game;
extern more_t more;

#define HIT_LEFT  1
#define HIT_RIGHT 2

#define DOOR_BARRIER 1      /* the barrier is gone */
#define DOOR_TYME    2      /* the tyme machine has its energy */

#define HELP_REFIT   0x01   /* the ship had a full refit */
#define HELP_CLOAKED 0x02   /* a droid took a photo with the cloak */
#define HELP_PHOTO   0x04   /* and one without */
#define HELP_HELLO   0x08   /* Derby IV said hello */
#define HELP_GLUED   0x10   /* the photo is on the card */

#define DEED_BOMB    0x01   /* the lifeboat went to Reef */
#define DEED_GUARDS  0x02   /* the guardians gave the tyme machine */
#define DEED_WARNED  0x04

/* Objects that the rules know. */
enum {
    CLOAK = 1, BLANK_CARD, VALID_CARD, FILM, PHOTOGRAPH, STAR_MAP, GADGET, CAMERA,
    SNAPSHOT, GLUE, RESISTOR, TALISMAN, SUNDIAL, NOTE, BROKEN_GLASS, VALVE, BYPASS,
    PART_1, PART_2, PART_3, ANKH, BOOTS, BELT, FLUX, SCROLL, FISH, GAS_MASK, SHIELD,
    RUNES, POTATOES, TANKARD, RING, TERMINAL, ARMOUR, MIRROR, LASER, TORCH, UMBRELLA,
    AXE, TRUMPET, MANUAL, HEART, ADVERT, BOMB, BOTTLE, TAPE, FOOD_1, FOOD_2, FOOD_3
};
#define NOWHERE 0x63

/* --- main memory ------------------------------------------------------------- */

/* What a far call gets when it needs more than one number. */
typedef struct { uint8_t bank; uint16_t a; uint8_t n, x, y, flip; } ask_t;
extern ask_t ask;

void frame_wait(void);              /* the end of the visible lines */
void wall_need(uint8_t area) FASTCALL;  /* loads it, when it is not the one in RAM */
#define AREAS 8
void step_wait(void);               /* a fiftieth of a second, with its rules */
void keys_wait_up(void);            /* until fire is up */
void *picture_find(uint16_t n) FASTCALL;    /* its pic_t, in main memory, until the next call */
extern volatile uint8_t palette_shown;  /* for NextReg 0x43: which palettes are on */
extern volatile uint8_t palette_busy;   /* 1: the interrupt leaves the palettes alone */
extern uint8_t colours_wait;        /* 1: the wall that is in RAM has new colours */
extern uint8_t hero_shown;          /* 0: no sprites of the player */

/* Bank view. */
void *view_boot(void);
void *view_window(void *n);
void *view_menu(void *n);
void *view_text(void);
void *view_command_new(void);
void *view_command_text(void);
void *view_pick(void);
void *view_inner(void);
void *view_room(void);
void *view_person(void);
void *view_thing(void);
void *view_scenery(void);
void *view_panel(void);
void *view_title(void);
void *view_set(void);              /* field ask.x of window ask.n; 0xFF: its number of lines */
void *view_control(void);          /* the name of the control, on the title */
void *view_keys_now(void);
void *view_keys(void);
void *view_screen(void *n);
void *view_back(void);
void *view_face(void);
void *view_flight(void);
void *view_star_step(void);
void *view_arrive(void);
void *view_beam(void);
void *view_magic(void);
void *view_reels(void);
void *view_leaving(void);

/* Bank load. */
void *load_all(void);               /* everything that stays in RAM */
void *load_wall(void *area);        /* the wall of an area, when it is another one */
void *load_screen(void *n);
void *save_write(void);
void *save_read(void);

/* What the player sets, and what outlives a game. */
typedef struct {
    uint8_t control;        /* CONTROL_* */
    uint8_t plain;          /* the player in one colour, as with the original's attributes */
    uint8_t music;
    uint8_t keys[5];        /* left, right, up, down, fire: row * 5 + column */
} settings_t;
extern settings_t settings;
#define CONTROL_KEYS     0
#define CONTROL_KEMPSTON 1
#define CONTROL_CURSOR   2
#define CONTROL_SINCLAIR 3

void keys_read(void);               /* the interrupt calls it */
uint8_t key_scan(void);             /* one key that is down, or NO_KEY */
#define NO_KEY 0xFF
void music_tick(void);
void music_start(void);
void music_stop(void);
void sprites_send(void);
void lights_send(void);

/* --- rules ------------------------------------------------------------------
 *
 * They never draw. A command ends with stop(STOP_*), which does not come back. */
#define STOP_COMMAND 1      /* the room again, and play on */
#define STOP_OVER    2
#define STOP_LOADED  3
void stop(uint8_t why) FASTCALL;

void *rules_new(void);      /* a new game */
void *rules_pass(void);     /* one pass of the player */
void *rules_command(void);  /* the menu of commands */
void *rules_tick(void);     /* a fiftieth of a second */
void *rules_enter(void);    /* the room is new, or is drawn again */
void *rules_boot(void);     /* once, before the first menu */
void *rules_help(void);      /* the pages with the keys and the people */
uint8_t options(void);      /* the menu that changes the game. 1: a saved game is loaded */
void game_over(uint8_t bank, uint16_t text);
uint8_t is_worn(uint8_t thing) FASTCALL;
uint8_t is_carried(uint8_t thing) FASTCALL;
uint16_t rules_score(void);

/* --- what the rules ask for ------------------------------------------------- */
extern uint8_t solid[24 * 32];      /* the room: SOLID_* for each cell */
#define SOLID_FLOOR 0x80
#define SOLID_WALL  0x40
#define SOLID_ROOF  0x10

#define KEY_LEFT  1
#define KEY_RIGHT 2
#define KEY_UP    4
#define KEY_DOWN  8
#define KEY_FIRE  16
#define KEY_BREAK 32
uint8_t keys_now(void);

void show_step(void);               /* the player moved: one frame */
void show_keys(void);               /* the letters of the keys, in window 8 */
void show_panel(void);              /* the window above the room */
void show_room(void);               /* all of it, new */
void show_wait(uint8_t frames) FASTCALL;    /* 0: until fire */

void window(uint8_t n) FASTCALL;    /* opens window n */
void menu(uint8_t n) FASTCALL;      /* and one with a pointer */
void window_lines(uint8_t n, uint8_t lines);
void window_set(uint8_t n, uint8_t field, uint8_t v);
void text(uint8_t bank, uint16_t a);    /* in the open window */
void text_nth(uint8_t bank, uint16_t a, uint8_t n);
uint8_t pick(void);                 /* the line of the menu that the player chooses */
void press_fire(void);              /* a window that waits */
void command_new(void);             /* clears the line of the command */
void command_text(uint8_t bank, uint16_t a);
void command_nth(uint8_t bank, uint16_t a, uint8_t n);
void number(uint8_t bank, uint16_t a, uint8_t n);   /* writes 3 digits in a text */
void ink(uint8_t attribute) FASTCALL;
uint8_t inner_x(void);
uint8_t inner_y(void);
void picture_person(uint8_t n, uint8_t x, uint8_t y);
void picture_thing(uint8_t thing, uint8_t x, uint8_t y);
void picture_scenery(uint8_t n, uint8_t x, uint8_t y, uint8_t flip);
void screen_whole(uint8_t n) FASTCALL;  /* SCREEN_*: a full screen, until the room is drawn */
void screen_back(void);              /* and the picture before it */
void show_leaving(void);            /* he falls through the black hole */
#define SCREEN_FLASH  0
#define SCREEN_ADVERT 1
#define SCREEN_MAP    2
#define SCREEN_TITLE  3
void face(uint8_t planet) FASTCALL;
void flight(uint8_t from, uint8_t to, uint8_t speed);
void flight_step(uint8_t first) FASTCALL;
void flight_arrive(uint8_t to) FASTCALL;
void flight_end(void);
void beam(void);                    /* the transporter works */
void magic(void);                   /* colours run over the room */
void reels(uint8_t *digits);        /* the player sets three digits */

/* The names that a text can have in it. */
extern uint8_t what, who;           /* an object, a person */

#define SOUND_FIRE   0
#define SOUND_OPEN   1
#define SOUND_ASK    2
#define SOUND_NOTE   3
#define SOUND_FLIGHT 4
void sound(uint8_t n) FASTCALL;

#endif
