/* The menu of commands, and the commands about objects. */
#include "rules.h"

/* --- windows with a question ------------------------------------------------- */

void open_sized(uint8_t win, uint8_t bank, uint16_t a)
{
    window_lines(win, rd(bank, a));
    window(win);
    text(bank, a + 1);
}

void say(uint8_t win, uint8_t bank, uint16_t a)
{
    open_sized(win, bank, a);
    press_fire();
}

void end_with(uint8_t win, uint8_t bank, uint16_t a)
{
    say(win, bank, a);
    stop(STOP_COMMAND);
}

void end_shown(void)
{
    press_fire();
    stop(STOP_COMMAND);
}

void confirm(void)
{
    sound(SOUND_ASK);
    menu(W_WEAR);
    text(IN_6, 0xC33E);
    if (pick())
        stop(STOP_COMMAND);
}

static uint8_t count(const uint8_t *list)
{
    uint8_t n = 0;

    while (n != HANDS && list[n])
        ++n;
    return n;
}

static void list_things(const uint8_t *list, uint8_t n)
{
    uint8_t i;

    for (i = 0; i != n; ++i) {
        text(IN_6, NEW_LINE);
        text_nth(IN_6, NAMES_THINGS, list[i]);
    }
}

/* The player chooses from a list that is not empty. `what` is the answer. */
static void choose_thing(const uint8_t *list, uint16_t title, uint16_t line)
{
    uint8_t n = count(list);

    sound(SOUND_OPEN);
    if (line) {
        command_new();
        command_text(IN_6, line);
    }
    window_lines(W_LIST, n + 3);
    menu(W_LIST);
    text(IN_6, title);
    list_things(list, n);
    what = list[pick()];
}

/* The same, and the answer goes to the line of the command. */
static void name_thing(const uint8_t *list, uint16_t title, uint16_t line)
{
    choose_thing(list, title, line);
    command_text(IN_MAIN, WHAT_TEXT);
}

/* What he carries now. */
void hands(void)
{
    uint8_t n = count(game.carried);

    window_lines(W_LIST, n ? n + 3 : 4);
    window(W_LIST);
    text(IN_6, 0xC5E3);
    if (n)
        list_things(game.carried, n);
    else
        text(IN_6, NAMES_THINGS);
    end_shown();
}

/* One of the people in the room. `who` is the answer. */
void choose_person(uint16_t title, uint16_t line)
{
    uint8_t here[PEOPLE], n = 0, i;

    sound(SOUND_NOTE);
    if (line) {
        command_new();
        command_text(IN_6, line);
    }
    for (i = 0; i != PEOPLE; ++i)
        if (game.person_at[i].room == more.room)
            here[n++] = i;
    if (!n)
        MESSAGE(W_NOTE, 0xC495);
    window_lines(W_PEOPLE, n + 4);
    menu(W_PEOPLE);
    text(IN_6, 0xC483);
    text(IN_6, title);
    for (i = 0; i != n; ++i) {
        who = here[i];
        text(IN_6, NEW_LINE);
        text(IN_MAIN, WHO_TEXT);
    }
    who = here[pick()];
    command_text(IN_MAIN, WHO_TEXT);
}

static void must_carry(void)
{
    if (!game.carried[0])
        MESSAGE(W_NOTE, 0xC44A);
}

/* --- the commands -------------------------------------------------------------- */

static uint8_t at_x(void)
{
    return game.x >> 3;
}

static uint8_t at_y(void)
{
    return (game.y >> 3) + 3;
}

static uint8_t weight(uint8_t n)
{
    return thing(n, 0) & 15;
}

static uint8_t weights(const uint8_t *list)
{
    uint8_t n = 0, i;

    for (i = 0; i != HANDS && list[i]; ++i)
        n += weight(list[i]);
    return n;
}

static void hands_free(void)
{
    if (game.carried[HANDS - 1])
        MESSAGE(W_NOTE, 0xC629);
}

/* Can he carry it too? His strength is the limit. */
static void lift(void)
{
    uint8_t left;

    hands_free();
    left = (game.me.strength & PERCENT) - weights(game.carried);
    if (!((uint8_t)(weight(what) - left) & 0x80))
        MESSAGE(W_NOTE, 0xC63A);
}

static void pick_up(void)
{
    uint8_t i, x = at_x(), y = at_y();
    place_t *p = game.thing_at;

    command_new();
    command_text(IN_6, 0xC5F8);
    for (i = 0; i != THINGS; ++i, ++p)
        if (p->room == more.room && p->y == y && (uint8_t)(p->x - (uint8_t)(x - 2)) < 5)
            break;
    if (i == THINGS)
        MESSAGE(W_NOTE, 0xC616);
    what = i;
    command_text(IN_MAIN, WHAT_TEXT);
    confirm();
    lift();
    add_to(game.carried, what);
    p->room = NOWHERE;
    hands();
}

static void put_down(uint8_t n)
{
    place_t *p = game.thing_at + n;

    p->room = more.room;
    p->x = at_x() + (game.x & 7 ? 1 : 0);
    p->y = at_y();
}

/* The places in some rooms where the transporter takes him. */
static uint8_t in_transporter(void)
{
    uint16_t a = 0x8413;
    uint8_t r;

    for (; (r = rd(IN_MAIN, a)) != 0xFF; a += 4)
        if (r == more.room)
            return game.x >= rd(IN_MAIN, a + 1) && game.x < rd(IN_MAIN, a + 2) && game.y == rd(IN_MAIN, a + 3);
    return 0;
}

static void drop(void)
{
    uint8_t kind;

    must_carry();
    name_thing(game.carried, 0xC650, 0xC660);
    confirm();
    if (in_transporter())
        MESSAGE(W_MAGIC, 0xC67C);
    if (what == BOMB)
        game_over(IN_4, 0xCD06);
    kind = thing(what, 0);
    if (kind & 0x10)
        MESSAGE(W_NOTE, 0xC669);
    drop_from(game.carried, what);
    put_down(kind & 0x80 ? BROKEN_GLASS : what);
    hands();
}

static uint8_t wanted(uint16_t a)
{
    uint8_t w;

    for (; (w = rd(IN_4, a)) != 0xFF; a += 2)
        if (w == who && rd(IN_4, a + 1) == what)
            return 1;
    return 0;
}

static void take(void)
{
    person_t *p;
    uint8_t *list;

    choose_person(0xC4AD, 0xC6E2);
    list = game.held[who];
    if (!list[0])
        MESSAGE(W_NOTE, 0xC6F5);
    choose_thing(list, 0xC6C9, 0);
    command_new();
    command_text(IN_6, 0xC6D9);
    command_text(IN_MAIN, WHAT_TEXT);
    command_text(IN_6, 0xC6EE);
    command_text(IN_MAIN, WHO_TEXT);
    confirm();
    p = game.people + who;
    p->happiness = add(p->happiness, -3);
    if (wanted(0xC800))
        MESSAGE(W_NOTE, 0xC708);
    lift();
    if ((p->happiness & PERCENT) < 30)
        MESSAGE(W_NOTE, 0xC708);
    drop_from(list, what);
    add_to(game.carried, what);
    hands();
}

void asleep_ends(void)
{
    if (!(game.people[who].flags & PERSON_ASLEEP))
        return;
    window(W_ASLEEP);
    text(IN_6, 0xC35E);
    end_shown();
}

/* A pack of food has ten meals. An empty one is back in its first place. */
static void feed(void)
{
    person_t *p = game.people + who;
    uint8_t n = what - FOOD_1;
    uint16_t a = 0x9B8A + 4 * n;
    place_t *at = game.thing_at + what;

    asleep_ends();
    if (!--more.meals[n]) {
        more.meals[n] = 10;
        at->room = rd(IN_MAIN, a + 1);
        at->x = rd(IN_MAIN, a + 2);
        at->y = rd(IN_MAIN, a + 3);
        drop_from(game.carried, what);
    }
    p->strength = add(p->strength, 25);
    p->stamina = add(p->stamina, 20);
    n = more.steps & 7;
    a = 0xC832;
    while (n)
        if (!rd(IN_4, a++))
            --n;
    open_sized(W_NOTE, IN_4, a);
    end_shown();
}

static void give(void)
{
    person_t *p;
    uint8_t *list;

    must_carry();
    name_thing(game.carried, 0xC71B, 0xC72B);
    command_text(IN_6, 0xC734);
    choose_person(0xC4BC, 0);
    confirm();
    if (wanted(0xC811))
        MESSAGE(W_NOTE, 0xC75F);
    p = game.people + who;
    p->happiness = add(p->happiness, 4);
    if (what >= FOOD_1 && what <= FOOD_3)
        feed();
    list = game.held[who];
    if (list[HANDS - 1])
        MESSAGE(W_NOTE, 0xC737);
    if ((p->strength & PERCENT) < (uint8_t)(weights(list) + weight(what)))
        MESSAGE(W_NOTE, 0xC749);
    if ((p->happiness & PERCENT) < 25)
        MESSAGE(W_NOTE, 0xC75F);
    add_to(list, what);
    drop_from(game.carried, what);
    hands();
}

/* --- examine --- */

static void tick(uint16_t a, uint8_t yes)
{
    wr(IN_6, a, yes ? 0x93 : 0x94);     /* the codes of two words: it can, it cannot */
}

static void examine_thing(void)
{
    uint8_t k;

    must_carry();
    window_set(W_THING, F_Y2, 15);
    name_thing(game.carried, 0xC774, 0);
    confirm();
    k = thing(what, 0);
    number(IN_6, 0xC839, k & 15);
    tick(0xC84C, k & 0x40);
    tick(0xC85C, k & 0x20);
    tick(0xC86C, thing(what, 1) & 8);
    window(W_THING);
    text(IN_6, 0xC821);
    text_nth(IN_6, NAMES_THINGS, what);
    text(IN_6, 0xC82C);
    window_set(W_ICON, F_INK, thing(what, 6));
    window(W_ICON);
    picture_thing(what, inner_x(), inner_y());
    end_shown();
}

static void examine_person(person_t *p)
{
    window_set(W_FIGURE, F_INK, p->ink);
    window(W_SELF);
    if (p == &game.me) {
        window_set(W_FIGURE, F_INK, game.ink);
        number(IN_4, 0xDCFA, (uint8_t)rules_score());
        number(IN_4, 0xDD09, more.days);
    }
    /* Fault: the magic level is the byte that has his colour. */
    number(IN_6, 0xC7CD, p->strength & PERCENT);
    number(IN_6, 0xC7E1, p->happiness & PERCENT);
    number(IN_6, 0xC7F3, p->stamina & PERCENT);
    number(IN_6, 0xC805, p->charisma & PERCENT);
    number(IN_6, 0xC819, p->ink & PERCENT);
    text(IN_6, 0xC7B8);
    text_nth(IN_4, 0xDCF0, (p->flags & PERSON_ASLEEP ? 32 : 0) + (p->caption & 63));
    if (p == &game.me || p->picture) {
        window(W_FIGURE);
        picture_person(p == &game.me ? 0 : p->picture, inner_x(), inner_y());
    }
    end_shown();
}

static void examine_ship(void)
{
    window_set(W_THING, F_Y2, 17);
    command_text(IN_6, 0xC921);
    confirm();
    if (more.room >= 12)
        MESSAGE(W_MAGIC, 0xC923);
    window(W_THING);
    text(IN_6, 0xC821);
    number(IN_6, 0xC8C9, game.life);
    number(IN_6, 0xC8E3, game.fuel);
    number(IN_6, 0xC8FB, game.impulse);
    number(IN_6, 0xC90F, game.shields);
    number(IN_6, 0xC91C, game.transputer);
    text(IN_6, 0xC879);
    picture_scenery(0x40, 13, 8, 0);
    picture_scenery(0x40, 17, 8, 1);
    end_shown();
}

static void examine(void)
{
    command_new();
    command_text(IN_6, 0xC787);
    menu(W_EXAMINE);
    text(IN_6, 0xC790);
    switch (pick()) {
    case 0:
        examine_thing();
        break;
    case 1:
        window_set(W_FIGURE, F_X1, 17);
        choose_person(0xC4C7, 0);
        confirm();
        game.people[who].happiness = add(game.people[who].happiness, 5);
        examine_person(game.people + who);
        break;
    case 2:
        window_set(W_FIGURE, F_X1, 16);
        command_text(IN_6, 0xC872);
        confirm();
        who = ME_NAME;
        examine_person(&game.me);
        break;
    default:
        examine_ship();
    }
}

/* --- read, throw, blow, wear --- */

static void keys_text(void)
{
    static const uint16_t page[3] = { 0xC041, 0xC112, 0xC157 };
    uint8_t i;

    for (i = 0; i != 3; ++i) {
        window(7 + i);
        text(IN_6, page[i]);
        if (i == 1)
            show_keys();
        press_fire();
    }
}

void *rules_help(void)
{
    keys_text();
    return 0;
}

static void read(void)
{
    uint8_t n;
    uint16_t a = 0xD287;

    name_thing(game.carried, 0xD250, 0xD260);
    confirm();
    if (what == MANUAL) {
        keys_text();
        stop(STOP_COMMAND);
    }
    if (what == GADGET) {
        if (options())
            stop(STOP_LOADED);
        stop(STOP_COMMAND);
    }
    if (what == STAR_MAP) {
        screen_whole(SCREEN_MAP);
        end_shown();
    }
    if (!(thing(what, 0) & 0x20))
        MESSAGE(W_DEFY, 0xD269);
    n = thing(what, 3) & 31;
    while (n)
        if (!rd(IN_6, a++))
            --n;
    if (what == ADVERT) {
        screen_whole(SCREEN_ADVERT);
        press_fire();
    }
    MESSAGE(W_READ, a);
}

static void lands(uint8_t n, uint16_t message)
{
    place_t *at = game.thing_at + n;

    at->room = more.room;
    at->x = game.person_at[who].x;
    at->y = game.person_at[who].y + 3;
    drop_from(game.carried, what);
    MESSAGE(W_RESULT, message);
}

static void throw(void)
{
    person_t *p;

    name_thing(game.carried, 0xDAE5, 0xDAF6);
    command_text(IN_6, 0xDB00);
    choose_person(0xC4E0, 0);
    confirm();
    p = game.people + who;
    p->happiness = add(p->happiness, -4);
    switch (thing(what, 1) >> 5) {
    case 1:
        p->strength = add(p->strength, -10);
        if (!p->strength)
            game_over(IN_4, 0xCAED);
        break;
    case 2:
        break;
    case 3:
        game_over(IN_4, 0xCAED);
        break;
    case 4:
        game_over(IN_4, 0xCAC6);
        break;
    case 5:
        say(W_NOTE, IN_6, 0xDB54);
        break;
    case 6:
        lands(BROKEN_GLASS, 0xDB83);
        break;
    default:
        MESSAGE(W_RESULT, 0xDB05);
    }
    lands(what, 0xDB3A);
}

static void blow(void)
{
    name_thing(game.carried, 0xDBBB, 0xDBCB);
    confirm();
    if (thing(what, 0) & 0x40)
        MESSAGE(W_ARRIVED, 0xDBD4);
    MESSAGE(W_ARRIVED, more.room < 12 ? 0xDC13 : 0xDC3F);
}

static void wear(void)
{
    menu(W_WEAR);
    text(IN_6, 0xDC5F);
    if (!pick()) {
        must_carry();
        name_thing(game.carried, 0xDC7A, 0xDC70);
        confirm();
        if (game.worn[HANDS - 1])
            MESSAGE(W_NOTE, 0xDC89);
        if (!(thing(what, 1) & 8))
            MESSAGE(W_NOTE, 0xDCA1);
        drop_from(game.carried, what);
        add_to(game.worn, what);
        hands();
    }
    if (!game.worn[0])
        MESSAGE(W_NOTE, 0xC467);
    name_thing(game.worn, 0xDC78, 0xDC6E);
    confirm();
    hands_free();
    drop_from(game.worn, what);
    add_to(game.carried, what);
    hands();
}

/* --- which commands there are --------------------------------------------------- */

static uint8_t kinds(uint8_t field)
{
    uint8_t i, bits = 0;

    for (i = 0; i != HANDS && game.carried[i]; ++i)
        bits |= thing(game.carried[i], field);
    return bits;
}

/* One bit for each command after the first five. */
static uint16_t commands(void)
{
    uint16_t c = 1;
    uint8_t k = kinds(0);

    if (more.room == 49)
        c |= 1 << 1;
    if (k & 0x20)
        c |= 1 << 3;
    if (k & 0x40)
        c |= 1 << 6;
    k = kinds(1);
    if (k & 0xE0)
        c |= 1 << 4;
    if (k & 8 || game.worn[0])
        c |= 1 << 7;
    if (game.me.ink)
        c |= 1 << 5;
    if (more.room == 1 && !is_worn(CLOAK) && is_worn(VALID_CARD)) {
        c |= 1 << 10;
        if (has(game.held[0], STAR_MAP))
            c |= 1 << 8;
    }
    if (in_transporter())
        c |= 1 << 9;
    return c;
}

/* The glue in his hands gets between the card and the photograph. */
void glue(void)
{
    if (!is_carried(BLANK_CARD) || !is_carried(GLUE) || !is_carried(PHOTOGRAPH))
        return;
    drop_from(game.carried, PHOTOGRAPH);
    drop_from(game.carried, BLANK_CARD);
    add_to(game.carried, VALID_CARD);
    more.help |= HELP_GLUED;
    say(W_SPEECH, IN_4, 0xD2A3);
}

void *rules_command(void)
{
    uint16_t c, bits;
    uint8_t n = 0, i;

    sound(SOUND_OPEN);
    glue();
    c = commands();
    for (bits = c; bits; bits >>= 1)
        n += (uint8_t)bits & 1;
    window_lines(W_COMMANDS, n + 8);
    menu(W_COMMANDS);
    text(IN_6, 0xC504);
    for (i = 0, bits = c; bits; ++i, bits >>= 1)
        if ((uint8_t)bits & 1)
            text_nth(IN_6, 0xC548, i);
    n = pick();
    sound(SOUND_FIRE);
    if (n > 4) {
        n -= 4;
        for (i = 4, bits = c; n; ++i, bits >>= 1)
            if ((uint8_t)bits & 1)
                --n;
        n = i;
    }
    command_do(n);
    stop(STOP_COMMAND);
    return 0;
}

void command_do(uint8_t n)
{
    switch (n) {
    case 0:
        pick_up();
        break;
    case 1:
        drop();
        break;
    case 2:
        take();
        break;
    case 3:
        give();
        break;
    case 4:
        examine();
        break;
    case 5:
        command_people(n);
        break;
    case 8:
        read();
        break;
    case 9:
        throw();
        break;
    case 10:
        command_spell();
        break;
    case 11:
        blow();
        break;
    case 12:
        wear();
        break;
    default:
        command_ship(n);
    }
}
