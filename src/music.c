/* Plays the original's tune on the first AY. The orders, patterns, notes and pitches are those of
 * its RAM bank 4: docs/map.md has the format. music_tick runs 50 times a second. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>
#include "game.h"

#define VOICES  0xC20D          /* 3 records of 20 bytes, with where each voice starts */
#define PITCHES 0xC249
#define REST    0x80
#define DRUM    0x81
#define END     0xFF
#define SHIFT   12              /* added to each note */

enum { NONE, CHORD, BUZZ, SHAKE };

typedef struct {
    uint16_t first, order, at;
    uint8_t left;               /* fiftieths to the next note */
    uint8_t note, effect, count;
    uint8_t mixer, loud;
} voice_t;

static voice_t voices[3];
static uint8_t playing;
static uint8_t chord_mask, chord_at, chord_up;      /* of all the voices */

static uint8_t r4(uint16_t a)
{
    ZXN_WRITE_MMU1(PAGE_BANK4 + (uint8_t)((a >> 13) & 1));
    return *(uint8_t *)(0x2000 + (a & 0x1FFF));
}

static uint16_t w4(uint16_t a)
{
    return r4(a) | (uint16_t)r4(a + 1) << 8;
}

static void ay(uint8_t reg, uint8_t v)
{
    z80_outp(0xFFFD, reg);
    z80_outp(0xBFFD, v);
}

static void pitch(uint8_t n, uint8_t note, uint8_t more_low)
{
    uint16_t a = PITCHES + ((uint16_t)note << 1);

    ay(n << 1, r4(a) + more_low);
    ay((n << 1) + 1, r4(a + 1));
}

/* In the mixer of voice n: 1 is no tone, 8 is no noise. */
static void next_note(voice_t *v, uint8_t n)
{
    uint16_t a = v->at;
    uint8_t c;

    if (r4(a) == END) {
        if (r4(v->order + 1) == 0xFF)
            v->order = v->first;
        a = w4(v->order);
        v->order += 2;
    }
    c = r4(a++);
    if (c == REST || c == DRUM) {
        v->left = r4(a++);
        v->at = a;
        v->mixer = c == REST ? 9 : 1;
        if (c == DRUM) {
            ay(6, 20);
            ay(8 + n, 12);
        }
        return;
    }
    if (c & 0x80) {
        switch (c & 0x7F) {
        case 2:
            v->effect = CHORD;
            chord_mask = r4(a++);
            chord_at = r4(a++);
            chord_up = r4(a++) >> 1;
            break;
        case 3:
            v->effect = BUZZ;
            ay(11, r4(a++));
            ay(12, r4(a++));
            break;
        case 4:
            v->effect = NONE;
            break;
        default:
            v->effect = SHAKE;
        }
        c = r4(a++);
    }
    v->note = c + SHIFT;
    v->left = r4(a++);
    v->at = a;
    pitch(n, v->note, 0);
    v->mixer = 8;
    ay(8 + n, v->loud);
}

void music_start(void)
{
    uint8_t i, page = ZXN_READ_MMU1();
    uint16_t a = VOICES;
    voice_t *v = voices;

    playing = 0;
    for (i = 0; i != 14; ++i)
        ay(i, 0);
    for (i = 0; i != 3; ++i, ++v, a += 20) {
        v->first = w4(a);
        v->order = v->first + 2;
        v->at = w4(v->first);
        v->loud = r4(a + 14);
        v->effect = NONE;
        v->count = 0;
        next_note(v, i);
    }
    ZXN_WRITE_MMU1(page);
    playing = 1;
}

void music_stop(void)
{
    uint8_t i;

    playing = 0;
    for (i = 0; i != 14; ++i)
        ay(i, 0);
    ay(7, 0xBF);
}

void music_tick(void)
{
    uint8_t i, mixer = 0x80, page, starts;
    voice_t *v = voices;

    if (!playing)
        return;
    page = ZXN_READ_MMU1();
    for (i = 0; i != 3; ++i, ++v) {
        starts = !--v->left;
        if (starts)
            next_note(v, i);
        switch (v->effect) {
        case CHORD:
            v->count = (v->count + 1) & chord_mask;
            if (!v->count)
                pitch(i, v->note, 0);
            else if (v->count == chord_at)
                pitch(i, v->note + chord_up, 0);
            break;
        case BUZZ:
            if (starts)
                ay(13, 11);
            break;
        case SHAKE:
            v->count = (v->count + 1) & 7;
            if (!(v->count & 3))
                pitch(i, v->note, v->count >> 2);
            break;
        }
        mixer |= v->mixer << i;
    }
    ay(7, mixer);
    ZXN_WRITE_MMU1(page);
}
