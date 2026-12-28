/* Draws a room, with what is in it, and the panel above it. */
#include <stdint.h>
#include "view.h"
#include "spooge.h"
#include "dma/dma.h"
#include "load/scenery.h"

#define ROOM_LISTS 0x9B96
#define ROOM_OPEN  0xA0ED       /* the list of room 18 without its barrier */
#define INKS       0xA818
#define SOLIDS     0xA9F9
#define ROOM_NAMES 0xE39F
#define TOP        6            /* rows of cells above the room */

static const uint8_t places[SCENERY_COUNT][2] = SCENERY_PLACES;
static const uint8_t numbers[] = THING_NUMBERS;

void thing_draw(uint8_t n, uint8_t x, uint8_t y)
{
    uint8_t i = 0;

    while (numbers[i] != n)
        if (++i == sizeof numbers)
            return;
    picture(PIC_THING_02 + i, x, y);
}

static void scenery_draw(uint8_t n, uint8_t x, uint8_t y, uint8_t flip)
{
    uint16_t a = 0xC544 + ((uint16_t)n << 2);

    n -= SCENERY_FIRST;
    if (n >= SCENERY_COUNT || !places[n][0])
        return;
    /* The original draws a picture that is upside down one row lower. */
    blit(places[n][0], (uint16_t)places[n][1] << 6, rd(IN_MAIN, a), rd(IN_MAIN, a + 1), x, flip & FLIP_Y ? y + 1 : y, flip);
}

void *view_scenery(void)
{
    scenery_draw(ask.n, ask.x, ask.y, ask.flip);
    return 0;
}

void *view_thing(void)
{
    thing_draw(rd(IN_MAIN, 0x99FA + ((uint16_t)ask.n << 3) + 7), ask.x, ask.y);
    return 0;
}

void *view_person(void)
{
    if (ask.n)
        thing_draw(ask.n, ask.x, ask.y);
    else
        picture(PIC_KNIGHT_0, ask.x, ask.y);
    return 0;
}

/* --- the solid cells ------------------------------------------------------------- */

static void solid_block(uint8_t n, uint8_t x, uint8_t y, uint8_t flip)
{
    uint16_t a = SOLIDS + ((uint16_t)n << 2);
    uint8_t w = rd(IN_MAIN, a), h = rd(IN_MAIN, a + 1), cx = 0, cy = 0, run, v;

    a = rd(IN_MAIN, a + 2) | (uint16_t)rd(IN_MAIN, a + 3) << 8;
    while ((run = rd(IN_MAIN, a)) != 0) {
        v = rd(IN_MAIN, a + 1);
        a += 2;
        for (; run; --run) {
            if (cy > h)
                return;
            solid[((uint16_t)(y + (flip & FLIP_Y ? h - cy : cy)) << 5) + x + (flip & FLIP_X ? w - 1 - cx : cx)] = v;
            if (++cx == w) {
                cx = 0;
                ++cy;
            }
        }
    }
}

static void solid_new(void)
{
    uint16_t i;

    for (i = 0; i != 768; ++i)
        solid[i] = i < 192 || i >= 736 ? 0xFE : 0;
}

/* --- things that are no pictures in the original ------------------------------------- */

/* The colours of the floor belong to the area: 4 light ones, then 4 dark ones. */
#define C_FLOOR (C_WALL + 56)

static void glyph_clear(uint8_t c, uint8_t x, uint8_t y)
{
    uint8_t r, i, v;

    x <<= 3;
    y <<= 3;
    for (r = 0; r != 8; ++r)
        for (v = rd(IN_MAIN, 0xB800 + ((uint16_t)c << 3) + r), i = 0; v; v <<= 1, ++i)
            if (v & 0x80)
                plot(x + i, y + r, C_FLOOR + (r >> 1));
}

static void floor_draw(uint8_t c, uint8_t x)
{
    uint8_t r, i, v;

    x <<= 3;
    for (r = 0; r != 8; ++r)
        for (v = rd(IN_MAIN, 0xB800 + ((uint16_t)c << 3) + r), i = 0; i != 8; v <<= 1, ++i)
            plot(x + i, 184 + r, (v & 0x80 ? C_FLOOR : C_FLOOR + 4) + (r >> 1));
}

static void line_across(uint8_t y, uint8_t x, uint8_t w, uint8_t colour)
{
    uint8_t i;

    for (i = 0; i != w; ++i)
        plot(x + i, y, colour);
}

/* The end of a corridor: a wall of the ship, or of the caves. */
static void bulkhead(uint8_t x, uint8_t from, uint8_t rows)
{
    static const uint8_t steel[8] = { 0, 2, 4, 5, 5, 4, 3, 1 };
    uint8_t y, i, k;

    for (y = from << 3; rows; ++y, rows -= !(y & 7)) {
        k = (y & 31) == 0 ? 4 : (y & 31) == 31 ? 0 : 8;
        for (i = 0; i != 8; ++i)
            plot((x << 3) + (x ? 7 - i : i), y, C_WALL + 48 + (k == 8 ? steel[i] : k));
        if ((y & 31) == 8 || (y & 31) == 24)
            plot((x << 3) + 3, y, (uint8_t)(C_WALL + 54));
    }
}

/* The barrier of Murphy's moon. Its colours run. */
static void barrier(uint8_t x)
{
    uint8_t y, i, k;

    for (y = (TOP + 1) << 3; y != 184; ++y)
        for (i = 0; i != 16; ++i) {
            k = i < 8 ? i : 15 - i;
            if (k > 1 || (y ^ i) & 1)
                plot((x << 3) + i, y, C_LIGHTS + ((y + k * 3) >> 1 & 3) + (k > 4 ? 4 : 0));
        }
}

/* --- the room ---------------------------------------------------------------------- */

/* The ship, the lifeboat, Murphy's moon, the two starbases, Outpost, Hooper's asteroid, the tyme
 * machine: the last room of each. */
static const uint8_t last[AREAS] = { 11, 14, 19, 27, 35, 41, 45, 49 };

/* The wall of the area, from row 7 of the cells on. */
static void wall_draw(void)
{
    uint8_t area = 0, y, page = PAGE_WALL;
    uint16_t off = 0;

    while (more.room > last[area])
        ++area;
    wall_need(area);
    for (y = 0; y != 136; ++y) {
        if (!(y & 31))
            ZXN_WRITE_MMU0(y == 128 ? PAGE_WALL_END : page + (y >> 5));
        ZXN_WRITE_MMU2(target + ((uint8_t)(y + 48) >> 5));
        off = (uint16_t)(y & 31) << 8;
        sp_dma_copy((const void *)off, (uint8_t *)0x4000 + ((uint16_t)((y + 48) & 31) << 8), 256);
    }
}

static void name_draw(void)
{
    uint16_t a = ROOM_NAMES;
    uint8_t n = more.room, k, x, len;

    for (x = 0; x != 32; ++x)
        glyph(0x5D, x, 6, 0x47, 0);
    while (n)
        if (!rd(IN_6, a++))
            --n;
    k = rd(IN_6, a);
    if (!k)
        return;
    len = rd(IN_6, a + 1);
    x = (uint8_t)(32 - (len + 4)) >> 1 & 31;
    /* Three texts, one after the other: a mark, the name, a mark. */
    bar_text(IN_6, 0xDFE3, x, 6, k);
    bar_more(IN_6, a + 2);
    bar_more(IN_6, 0xDFE6);
}

static void things_draw(void)
{
    uint8_t i, bit, mask, v;
    uint16_t a;
    place_t *p = game.thing_at;
    uint8_t *s;

    for (i = 0; i != THINGS; ++i, ++p) {
        if (p->room != more.room)
            continue;
        a = 0x99FA + ((uint16_t)i << 3);
        thing_draw(rd(IN_MAIN, a + 7), p->x, p->y - 1);
        mask = rd(IN_MAIN, a + 4) & 15;
        v = rd(IN_MAIN, a + 5);
        s = solid + ((uint16_t)(uint8_t)(p->y - 1) << 5) + p->x;
        for (bit = 0; bit != 4; ++bit, mask >>= 1)
            if (mask & 1)
                s[(bit & 1) + (bit & 2 ? 32 : 0)] = v;
    }
}

static void people_draw(void)
{
    uint8_t i;
    place_t *p = game.person_at;

    for (i = 0; i != PEOPLE; ++i, ++p)
        if (p->room == more.room && game.people[i].picture)
            thing_draw(game.people[i].picture, p->x, p->y);
}

static uint16_t list_of_room(void)
{
    uint16_t a = ROOM_LISTS + ((uint16_t)more.room << 1);

    if (more.room == 18 && more.doors & DOOR_BARRIER)
        return ROOM_OPEN;
    return rd(IN_MAIN, a) | (uint16_t)rd(IN_MAIN, a + 1) << 8;
}

void *view_room(void)
{
    uint16_t a = list_of_room();
    uint8_t c[7], i, ink;

    target = PAGE_ROOM;
    solid_new();
    wall_draw();
    while ((c[0] = rd(IN_MAIN, a)) != 0) {
        for (i = 1; i != 7; ++i)
            c[i] = rd(IN_MAIN, a + i);
        a += c[0] >= 0xFC && c[0] & 1 ? 7 : 6;
        switch (c[0]) {
        case 0xFF:                          /* c[5] times the character c[6] */
            for (i = 0; i != c[5]; ++i)
                glyph_clear(c[6], c[3] + i, c[4]);
            break;
        case 0xFE:
            glyph_clear(c[5], c[3], c[4]);
            break;
        case 0xFD:                          /* a line on a wall: the bulkhead has its own */
            break;
        case 0xFC:                          /* a line across, from cell c[4] to c[5] */
            line_across(c[3], c[4] << 3, (uint8_t)(c[5] - c[4] + 1) << 3, (uint8_t)(C_WALL + 52));
            break;
        default:
            if (c[0] == 0xFB) {
                if (c[1] == 0x0D)
                    barrier(c[3]);
                else if (c[2])
                    bulkhead(c[3], TOP + 1, rd(IN_MAIN, SOLIDS + 1 + ((uint16_t)c[2] << 2)) + 1);
            } else {
                ink = c[1];
                if (c[0] == 0x3F)
                    helmet = ink - 0x13;    /* the only picture with colours by its place */
                scenery_draw(c[0], c[3], c[4], c[5]);
            }
            if (c[2])
                solid_block(c[2], c[3], c[4], c[5]);
        }
    }
    c[0] = rd(IN_MAIN, a + 3);
    for (i = 0; i != 32; ++i)
        floor_draw(c[0], i);
    things_draw();
    if (more.room == 11 && more.exits[11][1] == 0xFF)
        bulkhead(31, 19, 4);                /* the air lock is shut */
    people_draw();
    if (more.room == 1)
        space_show(more.planet, 80);
    name_draw();
    status_draw();
    target = PAGE_SHOWN;
    room_to_screen();
    colours_put();
    palette_show(0);
    return 0;
}

/* --- the panel ----------------------------------------------------------------------- */

void *view_panel(void)
{
    status_draw();
    return 0;
}

/* His strength, and what he carries, when he has the mirror. Else the ship and the planet. */
void status_draw(void)
{
    uint8_t i, x, y, k;

    boxes[1].frame_ink = 0x44 + (more.room & 3);
    boxes[15].frame_ink = 0x44 + ((more.room + 1) & 3);
    box_quick(1);
    if (!is_carried(MIRROR)) {
        box_text(IN_6, 0xC31E);
    } else {
        box_text(IN_6, 0xC422);
        for (y = 0; y != 8; ++y) {
            k = C_INK + 6 + (y < 2 ? 0 : y < 5 ? 1 : 2);
            for (x = 0; x != game.me.strength; ++x)
                plot(16 + x, 24 + y, k);
        }
        for (i = 0, x = 16; i != HANDS && game.carried[i]; ++i, x += 3)
            thing_draw(rd(IN_MAIN, 0x99FA + ((uint16_t)game.carried[i] << 3) + 7), x, 3);
    }
    bar_text(IN_6, 0xC35A, 10, 5, 0x46);
}
