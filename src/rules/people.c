/* Commands to people, the help that they give, and spells. */
#include "rules.h"

static person_t *whom;

static uint8_t stat(uint8_t v)
{
    return v & PERCENT;
}

/* It costs some goodwill. */
static void willing(uint8_t n)
{
    if (stat(whom->happiness) < n)
        MESSAGE(W_MAGIC, 0xCA79);
}

static void go_to_sleep(void)
{
    if (whom->flags & PERSON_ASLEEP)
        MESSAGE(W_MAGIC, 0xCA97);
    if (stat(whom->stamina) >= 70)
        MESSAGE(W_MAGIC, 0xCAAA);
    willing(30);
    whom->flags |= PERSON_ASLEEP;
    MESSAGE(W_MAGIC, 0xCAC1);
}

static void wake_up(void)
{
    if (!(whom->flags & PERSON_ASLEEP))
        MESSAGE(W_MAGIC, 0xCAD1);
    if (stat(whom->stamina) < 30)
        MESSAGE(W_MAGIC, 0xCAE3);
    willing(30);
    whom->flags &= ~PERSON_ASLEEP;
    MESSAGE(W_MAGIC, 0xCAFA);
}

static void go_away(void)
{
    whom->happiness = add(whom->happiness, -3);
    asleep_ends();
    if (whom->flags & PERSON_FIXED)
        MESSAGE(W_MAGIC, 0xCB2C);
    whom->stamina &= PERCENT;
    if ((whom->flags & PERSON_BOSS) == 2)
        MESSAGE(W_MAGIC, 0xCB3E);
    if (whom->stamina < 20)
        MESSAGE(W_MAGIC, 0xCB07);
    willing(20);
    game.person_at[who].room = NOWHERE;
    MESSAGE(W_MAGIC, 0xCB1E);
}

void command_people(uint8_t n)
{
    uint8_t boss;

    (void)n;
    choose_person(0xC4D2, 0xC966);
    command_text(IN_6, 0xC734);
    menu(W_COMMAND);
    text(IN_6, 0xC969);
    n = pick();
    command_nth(IN_6, 0xC9A6, n);
    confirm();
    whom = game.people + who;
    whom->happiness = add(whom->happiness, -6);
    if (is_worn(GAS_MASK))
        MESSAGE(W_DEFY, 0xCA35);
    boss = whom->flags & PERSON_BOSS;
    if (boss != 2) {
        if (is_worn(CLOAK))
            MESSAGE(W_DEFY, 0xC9D1);
        if (!boss && !is_worn(VALID_CARD))
            MESSAGE(W_DEFY, 0xC9EF);
        if (boss && is_worn(VALID_CARD))
            MESSAGE(W_DEFY, 0xCA12);
    }
    whom->happiness = add(whom->happiness, 7);
    switch (n) {
    case 0:
        go_to_sleep();
        break;
    case 1:
        wake_up();
        break;
    case 2:
        go_away();
        break;
    default:
        help();
    }
}

/* --- help ---------------------------------------------------------------------- */

static void cannot(void)
{
    end_with(W_MAGIC, IN_MAIN, 0x6AB6);
}

static uint8_t holds(uint8_t n)
{
    return has(game.held[who], n);
}

static void tells(uint16_t a)
{
    MESSAGE(W_NOTE, a);
}

/* The droid takes the bomb and the lifeboat to Reef. */
static void lifeboat(void)
{
    uint8_t i;
    place_t *p = game.person_at;

    more.deeds |= DEED_BOMB;
    more.exits[11][1] = more.exits[12][0] = 0xFF;
    for (i = 0; i != PEOPLE; ++i, ++p)
        if (p->room >= 12 && p->room <= 14)
            p->room = 11;
    game.person_at[who].room = 14;
    say(W_SPELLS, IN_6, 0xCBB2);
    MESSAGE(W_MAGIC, 0xCC66);
}

/* A droid with a camera and a film takes his photograph, with the cloak and without. */
static void photograph(void)
{
    uint8_t *list = game.held[who], bit, n;

    if (!holds(CAMERA) || !holds(FILM) || list[HANDS - 1])
        cannot();
    if (is_worn(CLOAK)) {
        bit = HELP_CLOAKED;
        n = SNAPSHOT;
    } else {
        bit = HELP_PHOTO;
        n = PHOTOGRAPH;
    }
    if (more.help & bit)
        cannot();
    more.help |= bit;
    add_to(list, n);
    screen_whole(SCREEN_FLASH);
    show_wait(50);
    screen_back();
    MESSAGE(W_RESULT, 0xCDA7);
}

static void droid(void)
{
    if (!is_worn(VALID_CARD)) {
        if (more.help & HELP_GLUED)
            cannot();
        photograph();
    }
    if (!holds(BOMB) || more.deeds & DEED_BOMB || more.room >= 12 || more.planet != 21)
        cannot();
    lifeboat();
}

/* Derby IV has a new thing to say after each step of the story. */
static void transputer(void)
{
    uint16_t a;

    if (!(more.help & HELP_HELLO)) {
        more.help |= HELP_HELLO;
        game.thing_at[BLANK_CARD].room = 3;
        say(W_SPELLS, IN_4, 0xCF27);
        say(W_SPEECH, IN_4, 0xCFDA);
        a = 0xD065;
    } else if (!(more.help & HELP_GLUED))
        a = 0xD0DD;
    else if (!more.escaped)
        a = 0xD177;
    else
        a = 0xD207;
    open_sized(W_SPELLS, IN_4, a);
    end_shown();
}

void help(void)
{
    /* What each person must hold, or not hold, for the answer. */
    static const struct { uint8_t need, without; uint16_t a; } answer[PEOPLE] = {
        { TANKARD, 0, 0xCCF7 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 },
        { RUNES, 0, 0xCEBE }, { POTATOES, 0, 0xCF20 }, { HEART, 0, 0xCF89 }, { 0, 0, 0xCFDB },
        { 0, 0, 0xD04C }, { 0, 0, 0 }, { BOOTS, 0, 0xD07E }, { 0, 0, 0xD0B5 },
        { 0, GLUE, 0xD119 }, { 0, 0, 0xD169 }, { 0, 0, 0xD1F7 }, { 0, 0, 0xD21B }
    };

    asleep_ends();
    wr(IN_MAIN, 0x6AB9, ' ');           /* no full stop: digits come here for the transporter */
    if (!(whom->charisma & 0x80))
        cannot();
    if (stat(whom->stamina) < 10)
        MESSAGE(W_MAGIC, 0xCB9C);
    willing(10);
    switch (who) {
    case 0:
        if (holds(TANKARD))
            cannot();
        tells(0xCCF7);
        break;
    case 1:
        if (has(game.held[0], STAR_MAP))
            cannot();
        tells(0xCD2B);
        break;
    case 2:
    case 3:
        droid();
        break;
    case 9:
        transputer();
        break;
    default:
        if (answer[who].need && !holds(answer[who].need))
            cannot();
        if (answer[who].without && holds(answer[who].without))
            cannot();
        tells(answer[who].a);
    }
}

/* --- spells -------------------------------------------------------------------- */

#define NO_SPELL 0xDA71

static void no_spell(void)
{
    MESSAGE(W_RESULT, NO_SPELL);
}

static void power(uint8_t n)
{
    if ((game.me.ink & PERCENT) < n)
        no_spell();
}

static void pay(uint8_t n)
{
    game.me.ink = (game.me.ink & 0x80) | (uint8_t)((game.me.ink & PERCENT) - n);
}

static void barrier(void)
{
    if (more.doors & DOOR_BARRIER || more.room != 18)
        end_with(W_MAGIC, IN_4, 0xD72A);
    if (!is_worn(TALISMAN))
        no_spell();
    power(55);
    pay(55);
    magic();
    more.doors |= DOOR_BARRIER;
    end_with(W_MAGIC, IN_4, 0xD751);
}

static void ask_oracle(void)
{
    uint16_t a = 0xD357;
    uint8_t n;

    if (!is_carried(RUNES))
        no_spell();
    power(30);
    pay(30);
    if (more.oracle == 9)
        more.oracle = 0xFF;
    n = ++more.oracle;
    while (n)
        if (!rd(IN_4, a++))
            --n;
    end_with(W_MAGIC, IN_4, a);
}

static void fortify(person_t *p)
{
    p->strength = add(p->strength, 25);
    p->happiness = add(p->happiness, 25);
    p->stamina = add(p->stamina, 25);
    p->charisma = add(p->charisma, 25);
    game.me.ink &= 0x80;
    magic();
    end_shown();
}

static void lightning(void)
{
    uint8_t i, r = more.room;
    place_t *p = game.thing_at + PART_1;

    power(65);
    pay(65);
    magic();
    if (r == 16 || r == 17 || r == 38 || r == 39 || r == 43)
        game_over(IN_4, 0xD90F);
    if (r == 49 && !(more.doors & DOOR_TYME)) {
        more.doors |= DOOR_BARRIER | DOOR_TYME;
        more.score += 5;
        end_with(W_MAGIC, IN_4, 0xD7D9);
    }
    for (i = 0; i != 3; ++i)
        if (p[i].room != r)
            end_with(W_MAGIC, IN_4, 0xD775);
    for (i = 0; i != 3; ++i)
        p[i].room = NOWHERE;
    game.thing_at[SUNDIAL].room = r;
    game.thing_at[SUNDIAL].x = p[1].x;
    game.thing_at[SUNDIAL].y = p[1].y;
    more.score += 5;
    end_with(W_MAGIC, IN_4, 0xD877);
}

static void call(void)
{
    uint8_t n, i;
    uint16_t a;
    place_t *at;

    sound(SOUND_NOTE);
    window_lines(W_PEOPLE, rd(IN_MAIN, 0x7E1A));
    menu(W_PEOPLE);
    text(IN_6, 0xC483);
    text(IN_6, 0xC4D7);
    for (i = 1; (who = rd(IN_MAIN, 0x7E1A + i)) != 0xFF; ++i) {
        text(IN_6, NEW_LINE);
        text(IN_MAIN, WHO_TEXT);
    }
    n = pick();
    who = rd(IN_MAIN, 0x7E1B + n);
    command_text(IN_MAIN, WHO_TEXT);
    confirm();
    if ((game.me.ink & PERCENT) != 100 || !is_worn(TALISMAN))
        no_spell();
    pay(100);
    whom = game.people + who;
    at = game.person_at + who;
    if (whom->flags & PERSON_ASLEEP)
        a = 0xCDEB;
    else if (stat(whom->strength) < 40)
        a = 0xCE19;
    else if (stat(whom->stamina) < 40)
        a = 0xCE35;
    else if (stat(whom->happiness) < 40)
        a = 0xCE59;
    else if (stat(whom->charisma) >= 90)
        a = 0xCE81;
    else if (at->room == more.room)
        a = 0xCEAB;
    else {
        at->room = more.room;
        a = 0xCDBA;
    }
    open_sized(W_CALLED, IN_6, a);
    magic();
    end_shown();
}

void command_spell(void)
{
    uint8_t n;

    command_new();
    command_text(IN_6, 0xDA36);
    window_lines(W_SPELLS, rd(IN_6, 0xDA3D));
    menu(W_SPELLS);
    text(IN_6, 0xDA3E);
    n = pick();
    command_new();
    command_nth(IN_6, 0xDAAE, n);
    if (n != 2 && n != 5)
        confirm();
    switch (n) {
    case 0:
        barrier();
        break;
    case 1:
        ask_oracle();
        break;
    case 2:
        choose_person(0xC4F9, 0xDACE);
        confirm();
        fortify(game.people + who);
        break;
    case 3:
        fortify(&game.me);
        break;
    case 4:
        lightning();
        break;
    case 5:
        call();
        break;
    default:
        magic();
        game_over(IN_4, 0xCB05);
    }
}
