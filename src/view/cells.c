/* Cells, pictures and dots on Layer 2. */
#include <stdint.h>
#include "view.h"
#include "spooge.h"
#include "dma/dma.h"

#define FONT_PAGE (PAGE_MAIN + ((0xB800 - 0x6680) >> 13))
#define FONT_AT   ((0xB800 - 0x6680) & 0x1FFF)

uint8_t target = PAGE_SHOWN;

static uint8_t *cell(uint8_t x, uint8_t y)
{
    ZXN_WRITE_MMU2(target + (y >> 2));
    return (uint8_t *)0x4000 + ((uint16_t)(y & 3) << 11) + (x << 3);
}

uint8_t light;

uint8_t paper_of(uint8_t attribute) FASTCALL
{
    static const uint8_t lights[4] = {
        (uint8_t)(C_LIGHT + 1), (uint8_t)C_LIGHT, (uint8_t)(C_LIGHT + 2), (uint8_t)(C_INK + 1)
    };

    attribute = attribute >> 3 & 7;
    if (light && attribute >= 4)
        return lights[attribute - 4];
    return attribute + (uint8_t)C_PAPER;
}

/* The 8 rows of a glyph. `shade` has the ink for each row. */
static const uint8_t *g_bits;
static uint8_t *g_to;
static uint8_t g_paper;
/* WORKAROUND(z88dk #3217): the plain form is  static uint8_t g_ink[8];  z80asm warns "integer range"
 * for an index into an array of a bank, but not through a pointer. */
static uint8_t ink_rows[8];
static uint8_t *g_ink = ink_rows;

static void glyph_rows(void) __naked
{
    __asm
        push ix
        ld de,(_g_bits)
        ld hl,(_g_to)
        ld ix,_ink_rows
        ld b,8
    gr_row:
        ld a,(de)
        inc de
        push de
        ld e,a
        ld a,(_g_paper)
        ld c,a
        ld d,(ix+0)
        inc ix
        push bc
        ld b,8
    gr_dot:
        ld a,c
        rl e
        jr nc,gr_put
        ld a,d
    gr_put:
        ld (hl),a
        inc l
        djnz gr_dot
        pop bc
        pop de
        ld a,l
        sub 8
        ld l,a
        inc h
        djnz gr_row
        pop ix
        ret
    __endasm;
}
/* C: for each row, for each bit from the left: *to = bit ? ink[row] : paper. */

/* across: the shades go from left to right, for the sides of a frame. */
void glyph(uint8_t c, uint8_t x, uint8_t y, uint8_t attribute, uint8_t across)
{
    static const uint8_t shades[8] = { 0, 0, 1, 1, 1, 2, 2, 2 }, flat[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
    const uint8_t *shade = attribute & 7 ? shades : flat;
    uint8_t i, ink = C_INK + (attribute & 7) * 3, v, bit;
    uint8_t *to;

    g_paper = paper_of(attribute);
    ZXN_WRITE_MMU0(FONT_PAGE);
    g_bits = (const uint8_t *)FONT_AT + ((uint16_t)c << 3);
    g_to = cell(x, y);
    if (!across) {
        for (i = 0; i != 8; ++i)
            g_ink[i] = attribute & 0x80 ? C_LIGHTS + i : ink + shade[i];    /* FLASH: colours that run */
        glyph_rows();
        return;
    }
    for (i = 0; i != 8; ++i) {
        v = g_bits[i];
        to = g_to;
        for (bit = 0; bit != 8; ++bit, v <<= 1)
            *to++ = v & 0x80 ? ink + shade[bit] : g_paper;
        g_to += 256;
    }
}

void fill_box(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour)
{
    uint8_t *p;
    uint8_t i;

    for (; h; --h, ++y) {
        p = cell(x, y);
        for (i = 0; i != 8; ++i, p += 256)
            sp_dma_fill(p, (uint16_t)w << 3, colour);
    }
}

/* --- pictures ---------------------------------------------------------------- */

static const uint8_t *b_from;
static uint8_t *b_to;
static uint16_t b_len;

/* One row, without the clear pixels. LDIRX and LDDRX leave them out. */
static void row_plain(void) __naked
{
    __asm
        ld hl,(_b_from)
        ld de,(_b_to)
        ld bc,(_b_len)
        ld a,C_CLEAR
        ldirx
        ret
    __endasm;
}

static void row_turned(void) __naked
{
    __asm
        ld hl,(_b_from)
        ld de,(_b_to)
        ld bc,(_b_len)
        add hl,bc
        dec hl
        ld a,C_CLEAR
        lddrx
        ret
    __endasm;
}
/* C: for each pixel, if (*from != C_CLEAR) *to = *from; from goes up, or down from the end. */

/* A picture with the four colours C_TINT gets four others that belong to `helmet`. */
uint8_t helmet;

static void row_tint(uint8_t n)
{
    uint8_t *p = b_to;

    do {
        if ((uint8_t)(*p - C_TINT) < 4)
            *p += helmet << 2;
        ++p;
    } while (--n);
}

static void blit_rows(uint8_t w, uint8_t rows, uint8_t x, uint8_t y, uint8_t flip)
{
    int16_t next = w;

    b_len = w;
    if (flip & FLIP_Y) {
        b_from += (uint16_t)w * (uint8_t)(rows - 1);
        next = -next;
    }
    for (; rows; --rows, ++y) {
        ZXN_WRITE_MMU2(target + (y >> 5));
        b_to = (uint8_t *)0x4000 + ((uint16_t)(y & 31) << 8) + x;
        if (flip & FLIP_X)
            row_turned();
        else
            row_plain();
        if (helmet)
            row_tint(w);
        b_from += next;
    }
}

void blit(uint8_t page, uint16_t off, uint8_t w, uint8_t h, uint8_t x, uint8_t y, uint8_t flip)
{
    ZXN_WRITE_MMU0(page);
    ZXN_WRITE_MMU1(page + 1);
    b_from = (const uint8_t *)off;
    blit_rows(w << 3, h << 3, x << 3, y << 3, flip);
    helmet = 0;
}

void picture(uint16_t n, uint8_t x, uint8_t y)
{
    const pic_t *pic = (const pic_t *)picture_find(n);

    blit(pic->page, pic->off, (uint8_t)(pic->w >> 3), (uint8_t)(pic->h >> 3), x, y, 0);
}

/* The pointer of a menu stands on any row of pixels. */
void pointer_at(uint8_t x, uint8_t y)
{
    const pic_t *pic = (const pic_t *)picture_find(PIC_THING_02);

    ZXN_WRITE_MMU0(pic->page);
    b_from = (const uint8_t *)pic->off;
    blit_rows(16, 16, x, y, 0);
}

void plot(uint8_t x, uint8_t y, uint8_t colour)
{
    ZXN_WRITE_MMU2(target + (y >> 5));
    *((uint8_t *)0x4000 + ((uint16_t)(y & 31) << 8) + x) = colour;
}

/* The room goes to the screen. The copy starts under the picture and stays before the beam. */
void room_to_screen(void)
{
    uint8_t i;

    frame_wait();
    for (i = 0; i != 6; ++i) {
        ZXN_WRITE_MMU0(PAGE_ROOM + i);
        ZXN_WRITE_MMU2(PAGE_SHOWN + i);
        sp_dma_copy((const void *)0, (void *)0x4000, 0x2000);
    }
}
