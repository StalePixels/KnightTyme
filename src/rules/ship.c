/* The starship, the transporter, the communicator and the tyme machine. */
#include "rules.h"

#define CHART 0xADF6            /* 8 x 8 planets */

/* Gordon or Sarab must be awake. */
uint8_t pilots(void)
{
    if (game.people[0].flags & game.people[1].flags & PERSON_ASLEEP)
        return 0;
    game.people[0].happiness = add(game.people[0].happiness, 5);
    game.people[1].happiness = add(game.people[1].happiness, 5);
    who = 1;
    return 1;
}

static void need_pilots(void)
{
    if (!pilots())
        MESSAGE(W_DEFY, 0xE136);
    if (is_worn(GAS_MASK))
        MESSAGE(W_DEFY, 0xE148);
}

/* The planets around this one on the chart, in rows from the top. */
static uint8_t neighbours(uint8_t *list)
{
    uint8_t c = 0, n = 0, p;
    int8_t dx, dy, x, y;

    while (rd(IN_MAIN, CHART + c) != more.planet)
        ++c;
    for (dy = -1; dy != 2; ++dy)
        for (dx = -1; dx != 2; ++dx) {
            x = (c & 7) + dx;
            y = (c >> 3) + dy;
            if ((!dx && !dy) || x & 8 || y & 8)
                continue;
            p = rd(IN_MAIN, CHART + 8 * y + x);
            if (p)
                list[n++] = p;
        }
    return n;
}

static void crash(uint16_t why)
{
    say(W_NOTE, IN_6, why);
    game_over(IN_4, 0xCDA5);
}

static void move_ship(void)
{
    uint8_t list[8], n, i, to, speed, cost, left;
    uint16_t t;

    command_new();
    command_text(IN_6, 0xDCB5);
    n = neighbours(list);
    window_set(W_FLIGHT, F_Y2, n + 9);
    window_set(W_FLIGHT, F_HEAD, 1);
    menu(W_FLIGHT);
    text(IN_6, 0xDCC0);
    for (i = 0; i != n; ++i) {
        text(IN_6, NEW_LINE);
        text_nth(IN_6, NAMES_ROOMS, list[i]);
    }
    to = list[pick()];
    command_nth(IN_6, NAMES_ROOMS, to);
    command_text(IN_6, 0xC2D8);
    window_lines(W_FLIGHT, 14);
    window_set(W_FLIGHT, F_HEAD, 2);
    menu(W_FLIGHT);
    text(IN_6, 0xDCDD);
    text(IN_6, 0xDCEC);
    speed = pick();
    command_nth(IN_6, 0xDD15, speed);
    confirm();
    need_pilots();
    wr(IN_6, 0xC327, 0xBD);             /* for the name of the planet: on the way */
    rules_enter();
    flight(more.planet, to, speed);
    if (game.faults & 0x10)
        crash(0xDEA6);
    if (game.faults & 1)
        crash(0xDD34);
    if (game.faults & 2)
        crash(0xDD81);
    if (game.faults & 4)
        crash(0xDDD6);
    cost = (speed + 1) << 3;
    for (t = 0; t != 256; ++t) {
        if (t == 128 && more.deeds & DEED_BOMB && speed < 4)
            game_over(IN_4, 0xD992);
        flight_step(speed);
        left = more.burn;
        more.burn = left - cost;
        if (left < cost && !--game.fuel)
            game_over(IN_4, 0xCD66);
    }
    flight_end();
    if (game.faults & 8)
        crash(0xDE34);
    flight_arrive(to);
    wr(IN_6, 0xC327, 0x1C);
    more.planet = to;
    show_panel();
    if (to == 5 || to == 27)
        more.escaped = 1;
    MESSAGE(W_ARRIVED, 0xDCCA);
}

/* --- the transporter --------------------------------------------------------------- */

static void beam_over(uint8_t bank, uint16_t note, uint16_t why)
{
    rules_enter();
    beam();
    say(W_DEFY, bank, note);
    game_over(IN_4, why);
}

static void transport(void)
{
    uint8_t d[3], i, room = 2, x = 0x78, y = 0x78, r;
    uint16_t a = 0x83DD;

    command_new();
    command_text(IN_6, 0xDF3E);
    command_text(IN_6, 0xDFD4);
    window_lines(W_SPEECH, 13);
    window(W_SPEECH);
    text(IN_6, 0xDF4F);
    reels(d);
    for (i = 0; i != 3; ++i)
        wr(IN_MAIN, 0x6ABE + 2 * i, d[i]);
    command_text(IN_MAIN, 0x6ABD);
    confirm();
    if (!(more.help & HELP_REFIT))
        beam_over(IN_6, 0xDFD6, 0xCE2C);
    if (d[0] != '0' || d[1] != '0' || d[2] != '0') {
        while ((r = rd(IN_MAIN, a)) != more.planet && r != 99)
            a += 8;
        for (i = 0; i != 3; ++i)
            if (rd(IN_MAIN, ++a) != d[i])
                beam_over(IN_4, 0xCDFB, 0xCE96);
        room = rd(IN_MAIN, a + 1);
        x = rd(IN_MAIN, a + 2);
        y = rd(IN_MAIN, a + 3);
    }
    rules_enter();
    beam();
    if (more.planet == 28)
        game_over(IN_4, 0xDC7B);
    game.x = x;
    game.y = y;
    more.room = room;
    rules_enter();
    beam();
    end_with(W_SPEECH, IN_MAIN, 0x6ABB);
}

/* --- the communicator ---------------------------------------------------------------- */

#define FULL 200

static void refuel(void)
{
    uint8_t *info = game.planet_info[more.planet];
    uint16_t a = 0xE08A, sum;

    window(W_STATUS);
    text(IN_6, 0xE026);
    if (!*info)
        a = 0xE039;
    else if (*info == 0xFF)
        game.fuel = FULL;
    else {
        sum = game.fuel + *info;
        /* Fault: a planet with just enough says that it is too little. */
        if (sum > FULL) {
            *info = sum - FULL;
            sum = FULL;
        } else {
            *info = 0;
            a = 0xE055;
        }
        game.fuel = sum;
    }
    text(IN_6, a);
    end_shown();
}

static void refit(void)
{
    uint8_t n = game.planet_info[more.planet][1];

    window(W_STATUS);
    if (n & 0x80) {
        text(IN_6, 0xE0C1);
        game.faults = n;
        if (n == 0x80)
            more.help |= HELP_REFIT;
    } else
        text(IN_6, 0xE106);
    end_shown();
}

static void communicate(void)
{
    uint16_t a = 0xE014;
    uint8_t n;

    for (n = more.planet; n; )
        if (!rd(IN_4, a++))
            --n;
    if (!rd(IN_4, a))
        MESSAGE(W_DEFY, 0xE0DE);
    command_new();
    command_text(IN_6, 0xDFE9);
    window_lines(W_COMMANDS, rd(IN_6, 0xDFF4));
    menu(W_COMMANDS);
    text(IN_6, 0xDFF5);
    n = pick();
    command_nth(IN_6, 0xE09F, n);
    confirm();
    need_pilots();
    rules_enter();
    face(more.planet);
    if (n == 1)
        refuel();
    if (n == 2)
        refit();
    open_sized(W_TALK, IN_4, a);
    end_shown();
}

/* --- the tyme machine ------------------------------------------------------------------ */

static void tyme_machine(void)
{
    if (more.planet != 32)
        game_over(IN_4, 0xDC4F);
    if (!(more.doors & DOOR_TYME))
        game_over(IN_4, 0xDC0E);
    more.score += 5;
    magic();
    game.x = 0x78;
    game.y = 0x4B;
    show_leaving();
    window(32);
    text(IN_6, 0xC368);
    show_wait(0);
    game_over(IN_4, 0xCBA8);
}

void command_ship(uint8_t n)
{
    switch (n) {
    case 6:
        tyme_machine();
        break;
    case 13:
        move_ship();
        break;
    case 14:
        transport();
        break;
    case 15:
        communicate();
        break;
    }
}
