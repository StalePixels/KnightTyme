/* The player walks, jumps and falls, and goes from room to room. */
#include "rules.h"

/* The rows that he moves in each step of a jump. The fall reads them backwards. */
#define JUMP      0x983B
#define FALL_LAST 0x9848
#define FALL_FAST 7

/* Which side of him has a wall in the way of dx and dy. */
static void collide(void)
{
    uint8_t y = game.y + game.dy, n = y & 7 ? 5 : 4, hit;
    uint8_t *p = solid + ((uint16_t)(y >> 3) << 5);
    uint8_t left = (uint8_t)(game.x + game.dx) >> 3, right = (uint8_t)(game.x + game.dx + 15) >> 3;

    hit = more.edge;
    if (game.x >= 5 && game.x < 0xE6)
        hit = 0;
    for (; n; --n, p += 32) {
        if (p[left] & SOLID_WALL)
            hit |= HIT_LEFT;
        if (p[right] & SOLID_WALL)
            hit |= HIT_RIGHT;
    }
    more.blocked = hit;
}

/* He cannot go on in the direction of dx. */
static uint8_t stopped(void)
{
    uint8_t v = (uint8_t)game.dx ^ more.blocked;

    return v == 0xFF || v == 0xFD || v == 1 || v == 0;
}

static uint8_t roof(void)
{
    uint8_t *p = solid + ((uint16_t)((uint8_t)(game.y + game.dy) >> 3) << 5) + ((uint8_t)(game.x + 4) >> 3);

    if (!((p[0] | p[1] | p[-32] | p[-31]) & SOLID_ROOF))
        return 0;
    game.dy = 0;
    return 1;
}

static void step(void)
{
    game.x += game.dx;
    game.y += game.dy;
    show_step();
}

/* What a room does to him all the time that he is in it. */
static void dangers(void)
{
    switch (more.room) {
    case 16:
    case 43:
        if (!is_worn(CLOAK))
            game_over(IN_4, 0xCC41);
        break;
    case 17:
    case 38:
        if (!is_worn(BOOTS))
            game_over(IN_4, 0xCC14);
        break;
    case 37:
    case 44:
        if (!is_worn(GAS_MASK))
            game_over(IN_4, 0xCC6B);
        break;
    case 39:
        if (more.deeds & DEED_WARNED)
            break;
        more.deeds |= DEED_WARNED;
        say(W_NOTE, IN_4, 0xDA1A);
        rules_enter();
        break;
    case 40:
        if (!is_carried(SUNDIAL))
            game_over(IN_4, 0xCC9A);
        break;
    case 41:
        if (more.deeds & DEED_GUARDS)
            break;
        more.deeds |= DEED_GUARDS;
        more.score += 5;
        way_set(11, 1, 46);
        way_set(46, 0, 11);
        say(W_NOTE, IN_4, 0xDAB8);
        say(W_MAGIC, IN_4, 0xDB53);
        rules_enter();
        break;
    }
}

static void leave(uint8_t right, uint8_t x)
{
    uint8_t to = more.exits[more.room][right];

    more.edge = 0;
    if (to == 0xFF) {
        more.edge = right ? HIT_RIGHT : HIT_LEFT;
        return;
    }
    more.room = to;
    game.x = x;
    rules_enter();
}

static void between(void)
{
    game.dx = game.dy = 0;
    if (game.x < 3)
        leave(0, 0xE4);
    else if (game.x >= 0xE6)
        leave(1, 5);
    dangers();
}

static void fall(int8_t dx)
{
    uint16_t at = FALL_LAST;
    uint8_t *p;

    for (;;) {
        if (more.blocked)
            dx = 0;
        game.dy = (int8_t)rd(IN_MAIN, at);
        if (game.dy != FALL_FAST)
            --at;
        game.dx = dx;
        p = solid + ((uint16_t)((uint8_t)(game.y + (game.y & 7 ? 8 : 0) + 32) >> 3) << 5) + ((uint8_t)(game.x + 4) >> 3);
        if ((p[0] | p[1]) & SOLID_FLOOR) {
            game.dy = -game.y & 7;
            step();
            game.dx = game.dy = 0;
            return;
        }
        collide();
        if (stopped())
            game.dx = dx = 0;
        step();
        between();
    }
}

static void jump(int8_t dx)
{
    uint16_t at = JUMP;
    uint8_t v, hit;

    while (game.y >= 8 && (v = rd(IN_MAIN, at)) != 0) {
        game.dy = -(int8_t)v;
        game.dx = dx;
        collide();
        if (stopped())
            game.dx = dx = 0;
        hit = roof();
        step();
        if (hit)
            break;
        between();
        ++at;
    }
    fall(dx);
}

void *rules_pass(void)
{
    uint8_t k;

    between();
    fall(0);
    k = keys_now();
    if (k & KEY_BREAK)
        game_over(IN_4, 0xCAB3);
    collide();
    if (k & (KEY_LEFT | KEY_RIGHT)) {
        if (more.blocked & (k & KEY_LEFT ? HIT_LEFT : HIT_RIGHT))
            return 0;
        more.facing = k & KEY_LEFT;
        game.dx = k & KEY_LEFT ? -2 : 2;
        if (k & KEY_UP) {
            jump(game.dx);
            return 0;
        }
        game.dy = 0;
        step();
        fall(0);
        return 0;
    }
    if (k & KEY_UP) {
        jump(0);
        return 0;
    }
    if (k & KEY_FIRE)
        return (void *)1;
    step();
    return 0;
}

/* The room is new, or is drawn again. It costs him strength. */
void *rules_enter(void)
{
    uint8_t i;

    glue();
    if (game.me.strength)
        --game.me.strength;
    else {
        for (i = 0; !is_carried(FOOD_1 + i); )
            if (++i == 3)
                game_over(IN_4, 0xCBFE);
        --more.meals[i];
        window_lines(W_NOTE, rd(IN_4, 0xD323));
        window(W_NOTE);
        text(IN_4, 0xD324);
        game.me.strength = 25;
        press_fire();
    }
    more.been[more.room] = 1;
    show_room();
    if (!(more.deeds & DEED_BOMB) && more.planet == 22)
        game_over(IN_4, 0xCB62);
    return 0;
}
