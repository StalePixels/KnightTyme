/* Inside the rules. */
#ifndef RULES_H
#define RULES_H

#include "game.h"

/* Windows by their number in the original's table. */
#define W_COMMANDS 0
#define W_STATUS   1
#define W_READ     2
#define W_PEOPLE   3
#define W_LIST     4
#define W_WEAR     11
#define W_DEFY     12
#define W_NOTE     13
#define W_TALK     15
#define W_EXAMINE  16
#define W_SPEECH   17
#define W_SELF     18
#define W_FIGURE   19
#define W_THING    20
#define W_ICON     21
#define W_CALLED   22
#define W_COMMAND  23
#define W_FLIGHT   25
#define W_ARRIVED  27
#define W_MAGIC    29
#define W_SPELLS   30
#define W_ASLEEP   34
#define W_RESULT   35
#define F_X1    0           /* fields of a window */
#define F_Y2    3
#define F_FRAME 5
#define F_HEAD  6
#define F_INK   7

#define ME_NAME 0xCD        /* in `who`: the name of the player */

#define NAMES_THINGS 0xE15C
#define NAMES_ROOMS  0xE602
#define WHO_TEXT     0x8AC8
#define WHAT_TEXT    0x8AB5
#define NEW_LINE     0xC354

void way_set(uint8_t room, uint8_t right, uint8_t to);  /* the way out of a room */
uint8_t add(uint8_t v, int8_t n);           /* a percentage, with its flag kept */
uint8_t thing(uint8_t n, uint8_t field);    /* a byte of an object's record */
uint8_t has(const uint8_t *list, uint8_t n);
void drop_from(uint8_t *list, uint8_t n);
void add_to(uint8_t *list, uint8_t n);
void say(uint8_t win, uint8_t bank, uint16_t a);    /* a message that waits */
void end_with(uint8_t win, uint8_t bank, uint16_t a);   /* and ends the command */
void confirm(void);
void open_sized(uint8_t win, uint8_t bank, uint16_t a);

void command_do(uint8_t n);
void command_people(uint8_t n);
void command_ship(uint8_t n);
void command_spell(void);
void help(void);
void end_shown(void);           /* waits, and ends the command */
void glue(void);
void hands(void);               /* shows what he carries, and ends */
void choose_person(uint16_t title, uint16_t line);
void asleep_ends(void);
uint8_t pilots(void);

#define MESSAGE(win, a) end_with(win, IN_6, a)

#endif
