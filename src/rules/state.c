/* The state, a new game, the clock, and what all rules use. */
#include <string.h>
#include "rules.h"

game_t game;
more_t more;
uint8_t what, who;
uint8_t solid[24 * 32];

#define PLACE_STEPS 0xB10A      /* what each minute does to each person, awake then asleep */

/* Where the original has the start of each part of the state: offset in game_t, address, bytes. */
static const uint16_t starts[][3] = {
    { 0, 0x996A, 0x90 }, { 0x90, 0x96AD, 8 }, { 0x98, 0x96B5, 0x5A }, { 0xF2, 0x970F, 0x30 },
    { 0x122, 0x973F, 0x96 }, { 0x1B8, 0xAE36, 0x64 }
};
#define EXITS 0x97D5

void *rules_boot(void)
{
    uint8_t i;

    for (i = 0; i != 3; ++i)
        more.meals[i] = rd(IN_MAIN, 0x9B8A + 4 * i);
    return 0;
}

void way_set(uint8_t room, uint8_t right, uint8_t to)
{
    more.exits[room][right] = to;
}

static void start_state(void)
{
    uint8_t i, k;
    uint16_t a;
    uint8_t *p;

    for (i = 0; i != sizeof starts / sizeof *starts; ++i) {
        p = &game.life + starts[i][0];
        a = starts[i][1];
        for (k = (uint8_t)starts[i][2]; k; --k)
            *p++ = rd(IN_MAIN, a++);
    }
    for (k = 0; k != sizeof more.exits; ++k)
        (&more.exits[0][0])[k] = rd(IN_MAIN, EXITS + k);
}

void *rules_new(void)
{
    static uint8_t meals[3];

    /* Fault: a second game goes on with the packs of food of the first. */
    memcpy(meals, more.meals, sizeof meals);
    memset(&more, 0, sizeof more);
    memcpy(more.meals, meals, sizeof meals);
    start_state();
    way_set(11, 1, 12);
    way_set(12, 0, 11);
    way_set(46, 0, 0xFF);
    more.days = 30;
    more.planet = 13;
    more.room = 2;
    more.in_play = 1;
    return 0;
}

uint8_t add(uint8_t v, int8_t n)
{
    uint8_t p = (v & PERCENT) + n;

    if (p & 0x80)
        p = 0;
    if (p > 100)
        p = 100;
    if (v & 0x80)
        p |= 0x80;
    return p;
}

uint8_t thing(uint8_t n, uint8_t field)
{
    return rd(IN_MAIN, 0x99FA + 8 * (uint16_t)n + field);
}

uint8_t has(const uint8_t *list, uint8_t n)
{
    uint8_t i;

    for (i = 0; i != HANDS; ++i)
        if (list[i] == n)
            return 1;
    return 0;
}

uint8_t is_worn(uint8_t n) FASTCALL
{
    return has(game.worn, n);
}

uint8_t is_carried(uint8_t n) FASTCALL
{
    return has(game.carried, n);
}

void drop_from(uint8_t *list, uint8_t n)
{
    uint8_t i = 0;

    while (i != HANDS && list[i] != n)
        ++i;
    if (i == HANDS)
        return;
    for (; i != HANDS - 1; ++i)
        list[i] = list[i + 1];
    list[i] = 0;
}

void add_to(uint8_t *list, uint8_t n)
{
    while (*list)
        ++list;
    *list = n;
}

uint16_t rules_score(void)
{
    uint8_t n = 0, i;

    for (i = 0; i != ROOMS; ++i)
        n += more.been[i];
    --n;
    if (more.help & HELP_GLUED)
        n += 10;
    if (more.help & HELP_REFIT)
        n += 5;
    if (more.doors & DOOR_BARRIER)
        n += 6;
    if (more.deeds & DEED_BOMB)
        n += 10;
    return n + more.score;
}

void game_over(uint8_t bank, uint16_t a)
{
    more.in_play = 0;
    window_lines(24, rd(bank, a));
    window(24);
    number(IN_4, 0xCA9A, (uint8_t)rules_score());
    number(IN_4, 0xCAA9, more.days);
    text(IN_4, 0xCA7F);
    text(bank, a + 1);
    press_fire();
    stop(STOP_OVER);
}

/* --- the clock --------------------------------------------------------------- */

static void minute(void)
{
    uint8_t i, k;
    uint16_t a = PLACE_STEPS;
    person_t *p = game.people;

    for (i = 0; i != PEOPLE; ++i, ++p, a += 8) {
        k = p->flags & PERSON_ASLEEP ? 4 : 0;
        p->strength = add(p->strength, (int8_t)rd(IN_MAIN, a + k));
        p->happiness = add(p->happiness, (int8_t)rd(IN_MAIN, a + k + 1));
        p->stamina = add(p->stamina, (int8_t)rd(IN_MAIN, a + k + 2));
        p->charisma = add(p->charisma, (int8_t)rd(IN_MAIN, a + k + 3));
    }
    p = game.people;
    for (i = 0; i != PEOPLE; ++i, ++p) {
        if (!(p->stamina & PERCENT))
            p->flags |= PERSON_ASLEEP;
        else if ((p->stamina & PERCENT) == 100)
            p->flags &= ~PERSON_ASLEEP;
        if (i < 2 && !(p->happiness & PERCENT)) {
            who = i;
            game_over(IN_4, 0xCEE7);
        }
    }
}

/* The next of the people takes a step, if this one is not asleep and not here. */
static void walk(void)
{
    uint8_t x, left, to;
    place_t *at;
    person_t *p;

    more.walker = (more.walker + 1) & (PEOPLE - 1);
    p = game.people + more.walker;
    at = game.person_at + more.walker;
    if (p->flags & (PERSON_ASLEEP | PERSON_FIXED) || p->stamina & 0x80)
        return;
    if (at->room == more.room && !more.in_window)
        return;
    left = (more.days + more.walker) & 1;
    x = left ? at->x - 1 : at->x + 1;
    if (at->room == 18 && !(more.doors & DOOR_BARRIER) && x >= 12 && x <= 18)
        return;
    if (x != (left ? 0 : 30)) {
        at->x = x;
        return;
    }
    /* Fault: who went away has no room, and the original takes his way back from a table
     * of something else. So he comes again, in room 24 or 7. */
    if (at->room < ROOMS)
        to = more.exits[at->room][left ^ 1];
    else
        to = rd(IN_MAIN, EXITS + (uint8_t)(at->room << 1) + (left ^ 1));
    if (to == 0xFF)
        return;
    at->x = left ? 29 : 1;
    at->room = to;
}

void *rules_tick(void)
{
    if (!more.in_play)
        return 0;
    if (!(more.ticks & 7))
        walk();
    if (++more.ticks != 50)
        return 0;
    more.ticks = 0;
    if (++more.seconds != 60)
        return 0;
    more.seconds = 0;
    minute();
    game.me.ink = add(game.me.ink, 10);
    if (is_worn(TALISMAN))
        game.me.ink = add(game.me.ink, 10);
    if (++more.fifths != 5)
        return 0;
    more.fifths = 0;
    if (!--more.days)
        game_over(IN_4, 0xCF16);
    return 0;
}
