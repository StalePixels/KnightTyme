/* The title, the full screens, the choice of keys, and shows that change the colours. */
#include <stdint.h>
#include "view.h"
#include "spooge.h"
#include "dma/dma.h"

/* The colours of windows: 8 for the inside, then 3 shades for each of 8 inks. The bit in the
 * second byte puts them in front of the sprites. */
static const uint8_t papers[8] = { 0x00, 0x02, 0x60, 0x62, 0x0C, 0x0D, 0x6C, 0xB6 };
static const uint8_t lights[3] = { 0x5B, 0x59, 0xF9 };
static const uint8_t shades[8][3] = {
    { 0x00, 0xDB, 0x00 }, { 0x9F, 0x5B, 0x13 }, { 0xF2, 0xE8, 0xA4 }, { 0xFB, 0xEF, 0xAB },
    { 0xBE, 0x5C, 0x30 }, { 0xDF, 0x5F, 0x37 }, { 0xFE, 0xFC, 0xD0 }, { 0xFF, 0xFF, 0xB7 }
};

static void window_colours(uint8_t select)
{
    uint8_t i, k;

    ZXN_WRITE_REG(REG_PALETTE_CONTROL, select);
    ZXN_WRITE_REG(REG_PALETTE_INDEX, C_LIGHT);
    for (i = 0; i != 3; ++i) {
        ZXN_WRITE_REG(REG_PALETTE_VALUE_16, lights[i]);
        ZXN_WRITE_REG(REG_PALETTE_VALUE_16, 0x80 | (lights[i] & 1));
    }
    ZXN_WRITE_REG(REG_PALETTE_INDEX, C_PAPER);
    for (i = 0; i != 8; ++i) {
        ZXN_WRITE_REG(REG_PALETTE_VALUE_16, papers[i]);
        ZXN_WRITE_REG(REG_PALETTE_VALUE_16, 0x80);
    }
    for (i = 0; i != 8; ++i)
        for (k = 0; k != 3; ++k) {
            ZXN_WRITE_REG(REG_PALETTE_VALUE_16, shades[i][k]);
            ZXN_WRITE_REG(REG_PALETTE_VALUE_16, 0x80 | (shades[i][k] & 1));
        }
}

/* Layer 2 shows palette 0 for the rooms and palette 1 for the full screens. */
void palette_show(uint8_t second)
{
    palette_busy = 1;
    palette_shown = (palette_shown & 8) | (second ? RPC_SELECT_LAYER_2_PALETTE_1 | 4 : RPC_SELECT_LAYER_2_PALETTE_0);
    ZXN_WRITE_REG(REG_PALETTE_CONTROL, palette_shown);
    palette_busy = 0;
}

/* The colours that load_wall has loaded. */
void colours_put(void)
{
    uint8_t i, a, b;

    if (!colours_wait)
        return;
    colours_wait = 0;
    palette_busy = 1;
    for (i = 0; i != 192; ++i) {
        ZXN_WRITE_REG(REG_PALETTE_CONTROL, palette_shown | RPC_SELECT_TILEMAP_PALETTE_0);
        ZXN_WRITE_REG(REG_PALETTE_INDEX, i);
        a = ZXN_READ_REG(REG_PALETTE_VALUE_8);
        b = ZXN_READ_REG(REG_PALETTE_VALUE_16);
        ZXN_WRITE_REG(REG_PALETTE_CONTROL, (palette_shown & 0x0F) | RPC_SELECT_LAYER_2_PALETTE_0);
        ZXN_WRITE_REG(REG_PALETTE_VALUE_16, a);
        ZXN_WRITE_REG(REG_PALETTE_VALUE_16, b);
    }
    ZXN_WRITE_REG(REG_PALETTE_CONTROL, palette_shown);
    palette_busy = 0;
}

void *view_boot(void)
{
    boxes_load();
    window_colours(RPC_SELECT_LAYER_2_PALETTE_0);
    window_colours(RPC_SELECT_LAYER_2_PALETTE_1);
    return 0;
}

void *view_set(void)
{
    uint8_t *p = &boxes[ask.n].x1;

    if (ask.x == 0xFF)
        p[3] = p[2] + ask.y;
    else
        p[ask.x] = ask.y;
    return 0;
}

/* The picture is in RAM. It covers all, and the windows can open on it. */
static void whole(void)
{
    uint8_t i;

    frame_wait();
    for (i = 0; i != 6; ++i) {
        ZXN_WRITE_MMU0(PAGE_SCREEN + i);
        ZXN_WRITE_MMU2(PAGE_SHOWN + i);
        sp_dma_copy((const void *)0, (void *)0x4000, 0x2000);
    }
    palette_show(1);
}

void *view_screen(void *n)
{
    n;
    whole();
    return 0;
}

void *view_back(void)
{
    palette_show(0);
    room_to_screen();
    return 0;
}

/* --- the title ---------------------------------------------------------------------- */

void *view_control(void)
{
    static const uint8_t name[4] = { 0xD3, 0xD4, 0xD5, 0xD6 };
    uint8_t i;

    for (i = 0; i != 20; ++i)
        glyph(' ', 6 + i, 23, 0x4F, 0);
    wr(IN_MAIN, 0xB3A6, name[settings.control]);
    bar_text(IN_6, 0xB3A5, 6, 23, 0x4F);
    return 0;
}

void *view_title(void)
{
    palette_show(0);
    window_colours(RPC_SELECT_LAYER_2_PALETTE_0);
    boxes[6].y1 = 7;                    /* under the name of the game */
    boxes[6].y2 = 16;
    open_box(5);
    box_text(IN_6, 0xC2DD);
    view_menu((void *)6);
    box_text(IN_6, 0xC000);
    view_control();
    return 0;
}

/* The original has a letter for each key, in the order of key_scan. The places are in window 8. */
#define LETTERS 0xB503
#define letter(k) rd(IN_MAIN, LETTERS + (k))
static const uint8_t place[5][2] = { { 5, 6 }, { 18, 6 }, { 5, 8 }, { 18, 8 }, { 5, 10 } };

static void key_draw(uint8_t i, uint8_t k)
{
    glyph(letter(k) == ' ' ? 0x7F : letter(k), place[i][0], place[i][1], 0x47, 0);
}

void *view_keys_now(void)
{
    uint8_t i;

    for (i = 0; i != 5; ++i)
        key_draw(i, settings.keys[i]);
    return 0;
}

/* Five new keys, each a different one. ENTER leaves all as they are. */
void *view_keys(void)
{
    uint8_t i, k, j, keys[5];

    view_keys_now();
    while (key_scan() != NO_KEY)
        step_wait();
    for (i = 0; i != 5; ++i) {
        glyph('?', place[i][0], place[i][1], 0x78, 0);
        for (;;) {
            step_wait();
            k = key_scan();
            if (k == 30)
                return 0;
            if (k == NO_KEY || letter(k) == '-')
                continue;
            for (j = 0; j != i && keys[j] != k; ++j)
                ;
            if (j == i)
                break;
        }
        keys[i] = k;
        key_draw(i, k);
        while (key_scan() != NO_KEY)
            step_wait();
    }
    for (i = 0; i != 5; ++i)
        settings.keys[i] = keys[i];
    press_fire();
    return 0;
}

/* --- magic --------------------------------------------------------------------------- */

/* WORKAROUND(z88dk #3217): the plain form is  static uint8_t colours[192]; */
static uint8_t colour_bytes[192];
static uint8_t *colours = colour_bytes;

static uint8_t turned(uint8_t c, uint8_t by)
{
    uint8_t r = c >> 5, g = c >> 2 & 7, b = (c & 3) << 1, t;

    for (; by; --by) {
        t = r;
        r = g;
        g = b;
        b = t;
    }
    c = r << 5 | g << 2 | b >> 1;
    return c == 0xE3 ? 0xE2 : c;
}

/* The colours of the room run through each other. The original does it for 79 frames. */
void *view_magic(void)
{
    uint8_t i, k;

    palette_busy = 1;
    ZXN_WRITE_REG(REG_PALETTE_CONTROL, palette_shown);
    for (i = 0; i != 192; ++i) {
        ZXN_WRITE_REG(REG_PALETTE_INDEX, i);
        colours[i] = ZXN_READ_REG(REG_PALETTE_VALUE_8);
    }
    for (k = 0; k != 79; ++k) {
        step_wait();
        ZXN_WRITE_REG(REG_PALETTE_INDEX, 0);
        for (i = 0; i != 192; ++i)
            ZXN_WRITE_REG(REG_PALETTE_VALUE_8, i ? turned(colours[i], ((k + (i >> 2)) >> 2) % 3) : 0);
    }
    ZXN_WRITE_REG(REG_PALETTE_INDEX, 0);
    for (i = 0; i != 192; ++i)
        ZXN_WRITE_REG(REG_PALETTE_VALUE_8, colours[i]);
    palette_busy = 0;
    return 0;
}
