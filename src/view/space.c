/* What the big window of the bridge shows, the flights, and other shows. */
#include <stdint.h>
#include <z80.h>
#include "view.h"
#include "spooge.h"
#include "dma/dma.h"

#define VIEW_X 56               /* the window of the bridge, in pixels */
#define VIEW_Y 64
#define VIEW_W 144
#define VIEW_H 80
#define ROWS   160              /* a view: the sky, then what the window shows in orbit */

static uint16_t seed;

static uint8_t chance(void)
{
    uint8_t i, bit;

    for (i = 0; i != 5; ++i) {          /* one step moves only one bit */
        bit = (uint8_t)seed & 1;
        seed >>= 1;
        if (bit)
            seed ^= 0xB400;
    }
    return (uint8_t)seed ^ (uint8_t)(seed >> 8);
}

/* Row n of the view, through MMU0 and MMU1. */
static uint8_t *view_row(uint8_t n)
{
    uint16_t at = (uint16_t)n * VIEW_W;
    uint8_t page = PAGE_VIEW + (uint8_t)(at >> 13);

    ZXN_WRITE_MMU0(page);
    ZXN_WRITE_MMU1(page + 1);
    return (uint8_t *)(at & 0x1FFF);
}

/* A piece of the original's, into the view. It goes through a row in this bank. It covers the stars
 * that are there. A piece that is moved to the right goes on at the left edge, a row lower. */
/* WORKAROUND(z88dk #3217): the plain form is  static uint8_t line[VIEW_W];  z80asm warns "integer range"
 * for an index into an array of a bank, but not through a pointer. */
static uint8_t line_bytes[VIEW_W];
static uint8_t *line = line_bytes;

static void piece(uint16_t n, uint8_t row, uint8_t across)
{
    const pic_t *pic = (const pic_t *)picture_find(n);
    uint8_t i, y, h = (uint8_t)pic->h;
    uint16_t off = pic->off;
    uint8_t *p;

    for (y = 0; y != h; ++y, off += VIEW_W) {
        ZXN_WRITE_MMU0(pic->page);
        ZXN_WRITE_MMU1(pic->page + 1);
        p = (uint8_t *)off;
        for (i = 0; i != VIEW_W; ++i)
            line[i] = p[i];
        p = view_row(row + y) + across;
        for (i = 0; i != VIEW_W; ++i)
            *p++ = line[i] == C_CLEAR ? 0 : line[i];
    }
}

/* The colours of each planet are its own: a light and a dark ramp. */
static void planet_colours(uint8_t planet)
{
    static const uint8_t hue[12][2] = {
        { 0xE0, 0x03 }, { 0xFC, 0xA0 }, { 0x1C, 0x03 }, { 0x1F, 0x0C }, { 0xE3, 0x40 }, { 0xF0, 0x60 },
        { 0x9F, 0x02 }, { 0xBC, 0x44 }, { 0xEE, 0x81 }, { 0xFF, 0x25 }, { 0x5F, 0x81 }, { 0xD4, 0x24 }
    };
    uint8_t i, k, c, r, g, b;

    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_0);
    ZXN_NEXTREG(REG_PALETTE_INDEX, C_PLANET);
    for (k = 0; k != 2; ++k) {
        c = hue[(planet * 5 + planet / 7) % 12][k];
        r = c >> 5;
        g = c >> 2 & 7;
        b = (c & 3) << 1 | (c & 1);
        for (i = 1; i != 9; ++i) {
            /* Up to half of the ramp it gets its colour, then it goes to white. */
            c = i < 6 ? (uint8_t)(r * i / 5) << 5 | (uint8_t)(g * i / 5) << 2 | (uint8_t)(b * i / 5) >> 1
                      : (uint8_t)(r + (7 - r) * (i - 5) / 4) << 5 | (uint8_t)(g + (7 - g) * (i - 5) / 4) << 2
                        | (uint8_t)(b + (7 - b) * (i - 5) / 4) >> 1;
            if (c == 0xE3)
                c = 0xE2;
            ZXN_WRITE_REG(REG_PALETTE_VALUE_8, c);
        }
    }
}

/* The original has code for each kind of planet. Its address says which pieces there are. */
static void space_make(uint8_t planet)
{
    uint8_t i, x;
    uint16_t a = (uint16_t)planet << 8;
    uint16_t kind = rd(IN_1, 0xC031 + 2 * planet) | (uint16_t)rd(IN_1, 0xC032 + 2 * planet) << 8;

    ZXN_WRITE_MMU0(PAGE_VIEW);
    for (i = 0; i != 3; ++i) {
        ZXN_WRITE_MMU0(PAGE_VIEW + i);
        sp_dma_fill((void *)0, 0x2000, 0);
    }
    /* Planet n has the bytes of the ROM from n * 256 on, up to a 0. Each byte is the x of a star, and
     * the next one its y. */
    while ((x = rd(IN_ROM, a++)) != 0) {
        i = rd(IN_ROM, a) & 127;
        view_row(i + 16)[x & 127] = (uint8_t)a & 3 ? C_LIGHTS + 8 + ((uint8_t)a >> 2 & 3) : 1;
    }
    planet_colours(planet);
    switch (kind) {
    case 0xC096:
        piece(PIC_SPACE_DOME, 136, 0);
        break;
    case 0xC0A2:
        piece(PIC_SPACE_GLOBE, 136, 0);
        break;
    case 0xC0A7:
        piece(PIC_SPACE_EDGE, 136, 0);
        break;
    case 0xC0AC:
        piece(PIC_SPACE_HILL, 136, 0);
        break;
    case 0xC0B1:
        piece(PIC_SPACE_STARBASE, 96, 0);
        break;
    case 0xC0BD:
        piece(PIC_SPACE_MOONS, 104, 0);
        break;
    case 0xC0C9:
        piece(PIC_SPACE_MOON, 104, 0);
        break;
    case 0xC0D5:
        piece(PIC_SPACE_MOONS, 81, 96);
        piece(PIC_SPACE_GLOBE, 136, 0);
        break;
    case 0xC0E2:
        piece(PIC_SPACE_STATION, 87, 96);
        piece(PIC_SPACE_EDGE, 136, 0);
        break;
    case 0xC0EF:
        piece(PIC_SPACE_MOON, 80, 0);
        piece(PIC_SPACE_STATION, 104, 0);
        piece(PIC_SPACE_EDGE, 136, 0);
        break;
    }
}

/* Row `row` of the view, or a black one, on row y of the window. */
static void window_row(uint8_t y, uint8_t row)
{
    uint8_t *to;

    y += VIEW_Y;
    ZXN_WRITE_MMU2(target + (y >> 5));
    to = (uint8_t *)0x4000 + ((uint16_t)(y & 31) << 8) + VIEW_X;
    if (row == 0xFF)
        sp_dma_fill(to, VIEW_W, 0);
    else
        sp_dma_copy(view_row(row), to, VIEW_W);
}

void space_show(uint8_t planet, uint8_t from)
{
    uint8_t y;

    space_make(planet);
    for (y = 0; y != VIEW_H; ++y)
        window_row(y, from + y);
}

/* The heads of the pilots are in front of the window: its last rows are theirs. */
#define HEADS 80

/* Light fills the window when the star drive starts and stops. */
static void drive_flash(void)
{
    uint8_t i, y, k;

    for (i = 0; i != 29; ++i) {
        step_wait();
        k = C_LIGHTS + (i & 7);
        for (y = 0; y != VIEW_H; ++y) {
            ZXN_WRITE_MMU2(target + ((uint8_t)(y + VIEW_Y) >> 5));
            sp_dma_fill((uint8_t *)0x4000 + ((uint16_t)((uint8_t)(y + VIEW_Y) & 31) << 8) + VIEW_X,
                        VIEW_W, (y ^ i) & 1 ? k : 1);
        }
        step_wait();
    }
    for (y = 0; y != VIEW_H; ++y)
        window_row(y, 0xFF);
}

#define FAULTS 0x10

/* The planet goes down and away. */
void *view_flight(void)
{
    uint8_t k, y;

    for (k = 1; k != 80; ++k) {
        step_wait();
        step_wait();
        for (y = 0; y != VIEW_H; ++y)
            window_row(y, y < k ? k - 1 - y : 80 + y - k);
    }
    if (!(game.faults & FAULTS))
        drive_flash();
    return 0;
}

/* And the new one comes up. */
void *view_arrive(void)
{
    uint8_t k, y;

    drive_flash();
    space_make(ask.n);
    for (k = 1; k != 81; ++k) {
        step_wait();
        step_wait();
        for (y = 0; y != VIEW_H; ++y)
            window_row(y, y < VIEW_H - k ? 0xFF : y + k);
    }
    return 0;
}

/* --- stars at high speed ------------------------------------------------------------ */

#define STARS 40
typedef struct { int16_t x, y, dx, dy; uint8_t px, py; } star_t;
static star_t stars[STARS];
static uint16_t late;

static void star_new(star_t *s)
{
    int8_t dx, dy;

    do {
        dx = (int8_t)(chance() & 63) - 32;
        dy = (int8_t)(chance() & 31) - 16;
    } while (dx > -3 && dx < 3 && dy > -3 && dy < 3);
    s->x = dx << 5;
    s->y = dy << 5;
    s->dx = dx << 1;
    s->dy = dy << 1;
}

/* One step takes as long as in the original: less time at a higher speed. */
#define STEP_T(speed) (41400UL + 8470UL * (uint8_t)(9 - (speed)))
#define FRAME_T 70908UL

void *view_star_step(void)
{
    uint8_t i, speed = ask.n, k;
    int16_t x, y;
    star_t *s = stars;

    if (ask.x) {
        seed = 0x4B1D;
        late = 0;
        for (i = 0; i != STARS; ++i, ++s) {
            star_new(s);
            s->px = 0;
            s->x += s->dx * (int8_t)(i & 7);
            s->y += s->dy * (int8_t)(i & 7);
        }
        s = stars;
    }
    for (i = 0; i != STARS; ++i, ++s) {
        if (s->px)
            plot(s->px, s->py, 0);
        s->x += s->dx;
        s->y += s->dy;
        s->dx += s->dx >> 4;
        s->dy += s->dy >> 4;
        x = (s->x >> 5) + VIEW_W / 2;
        y = (s->y >> 5) + VIEW_H / 2;
        if (x < 0 || x >= VIEW_W || y < 0 || y >= VIEW_H) {
            star_new(s);
            s->px = 0;
            continue;
        }
        k = (uint8_t)(x < VIEW_W / 2 ? VIEW_W / 2 - x : x - VIEW_W / 2) >> 4;
        s->px = x + VIEW_X;
        s->py = y + VIEW_Y;
        plot(s->px, s->py, 2 + (k > 4 ? 4 : k));
    }
    {
        uint32_t t = (uint32_t)late + STEP_T(speed);

        for (; t >= FRAME_T; t -= FRAME_T)
            step_wait();
        late = (uint16_t)t;
    }
    return 0;
}

/* --- the transporter ----------------------------------------------------------------- */

static void area_row(uint8_t y, uint8_t x, uint8_t w, uint8_t colour)
{
    ZXN_WRITE_MMU2(PAGE_SHOWN + (y >> 5));
    if (colour) {
        sp_dma_fill((uint8_t *)0x4000 + ((uint16_t)(y & 31) << 8) + x, w, colour);
        return;
    }
    ZXN_WRITE_MMU0(PAGE_ROOM + (y >> 5));
    sp_dma_copy((const uint8_t *)((uint16_t)(y & 31) << 8) + x, (uint8_t *)0x4000 + ((uint16_t)(y & 31) << 8) + x, w);
}

/* The rows that have light. WORKAROUND(z88dk #3217): the plain form is  static uint8_t lit[32]; */
static uint8_t lit_rows[32];
static uint8_t *lit = lit_rows;

/* Lines of light cover the place where he stands. He goes, or comes, behind them. */
void *view_beam(void)
{
    uint8_t x = 8, w = 40, top = 80, rows = 72, i, k;

    if (more.room == 2) {
        x = 88;
        w = 80;
    } else if (more.room == 36) {
        x = 48;
        w = 24;
        top = 152;
        rows = 32;
    }
    seed = 0x7A31;
    for (i = 0; i != 32; ++i)
        lit[i] = top;
    for (i = 0; i != 64; ++i) {
        for (k = 0; k != 8; ++k) {
            uint8_t *p = lit + (((i & 3) << 3) + k);

            area_row(*p, x, w, 0);
            *p = top + chance() % rows;
            area_row(*p, x, w, C_INK + 15 + (chance() & 3) % 3 + (k & 1 ? 6 : 0));
        }
        if (i == 32)
            hero_shown = ask.n;
        step_wait();
    }
    for (i = 0; i != rows; ++i)
        area_row(top + i, x, w, 0);
    return 0;
}

/* --- others ----------------------------------------------------------------------------- */

/* The one who answers. A planet with nobody shows noise. */
void *view_face(void)
{
    uint8_t n = rd(IN_1, 0xCCF2 + ask.n), x, y, i, j;

    open_box(33);
    x = boxes[33].x1 + 1;
    y = boxes[33].y1 + 1;
    if (n) {
        picture(PIC_FACE_1 + n - 1, x, y);
        return 0;
    }
    x <<= 3;
    y <<= 3;
    for (j = 0; j != 40; ++j)
        for (i = 0; i != 48; ++i)
            plot(x + i, y + j, 1 + (chance() & 3));
    return 0;
}

/* Three reels with the digits. They turn while a key is down. */
static void reel_draw(uint8_t x, uint8_t digit, uint8_t shift)
{
    uint8_t row, r, v, i, c, k;
    uint8_t *p;

    for (row = 0; row != 40; ++row) {
        r = row + shift;
        c = (digit + 8 + (r >> 3)) % 10;
        v = rd(IN_MAIN, 0xB800 + (('0' + c) << 3) + (r & 7));
        k = row >= 16 && row < 24 ? C_INK + 21 : C_INK + 3 + (row < 8 || row >= 32 ? 0 : 1);
        ZXN_WRITE_MMU2(PAGE_SHOWN + ((uint8_t)(72 + row) >> 5));
        p = (uint8_t *)0x4000 + ((uint16_t)((uint8_t)(72 + row) & 31) << 8) + x;
        for (i = 0; i != 8; ++i, v <<= 1)
            *p++ = v & 0x80 ? k : C_PAPER;
    }
}

extern uint8_t reel[3];

/* The original turns a pixel in two frames, with a click in each. */
static void click(void)
{
    z80_outp(0xFE, 0);
    step_wait();
    z80_outp(0xFE, 0x10);
    z80_outp(0xFE, 0);
    step_wait();
}

void *view_reels(void)
{
    uint8_t n, k, x, s;

    for (n = 0; n != 3; ++n)
        reel_draw(48 + (n << 4), reel[n] = 0, 0);
    for (n = 0, x = 48; n != 3; ++n, x += 16) {
        keys_wait_up();
        for (;;) {
            step_wait();
            k = keys_now();
            if (k & KEY_FIRE)
                break;
            if (k & KEY_UP) {
                for (s = 1; s != 8; ++s) {
                    reel_draw(x, reel[n], s);
                    click();
                }
                reel[n] = reel[n] == 9 ? 0 : reel[n] + 1;
            } else if (k & KEY_DOWN) {
                reel[n] = reel[n] ? reel[n] - 1 : 9;
                for (s = 7; s; --s) {
                    reel_draw(x, reel[n], s);
                    click();
                }
            } else
                continue;
            reel_draw(x, reel[n], 0);
        }
        sound(SOUND_FIRE);
        reel_draw(x, reel[n], 0);
    }
    keys_wait_up();
    return 0;
}

/* The square of the way from the middle. */
static uint16_t across(uint8_t v, uint8_t middle)
{
    uint8_t d = v < middle ? middle - v : v - middle;

    return (uint16_t)d * d;
}

/* He falls through the black hole. */
void *view_leaving(void)
{
    uint8_t i, x;
    uint16_t away;

    for (i = 0; i != 6; ++i) {
        ZXN_WRITE_MMU2(PAGE_ROOM + i);
        sp_dma_fill((void *)0x4000, 0x2000, 0);
    }
    target = PAGE_ROOM;
    seed = 0x2B67;
    for (i = 0; i != 200; ++i)
        plot(chance(), chance() % 192, i & 1 ? C_LIGHTS + 8 + (i & 3) : 3);
    /* The hole: rings of light that turn into it, twice as wide as high. He is in the middle. */
    for (i = 0; i != 100; ++i)
        for (x = 0; x != 220; ++x) {
            away = ((uint16_t)across(x, 110) >> 2) + across(i, 50);
            if (away < 420)
                plot(x + 22, i + 42, 0);
            else if (away < 2450 && ((away >> 5) ^ x ^ i) & 3)
                plot(x + 22, i + 42, C_LIGHTS + (7 - ((away >> 7) & 7)));
        }
    target = PAGE_SHOWN;
    room_to_screen();
    return 0;
}
