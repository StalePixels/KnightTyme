/* Written by tools/map/tables.py from the tables of the original. */
#ifndef SCENERY_H
#define SCENERY_H

#define PAGE_SCENERY 80
#define SCENERY_PAGES 8
#define SCENERY_FIRST 0x28
#define SCENERY_COUNT 50

/* For each picture from SCENERY_FIRST on: its page, and its offset / 64. 0: no such picture. */
#define SCENERY_PLACES { \
    { 82, 72 }, \
    { 83, 102 }, \
    { 85, 106 }, \
    { 85, 121 }, \
    { 82, 116 }, \
    { 81, 123 }, \
    { 87, 21 }, \
    { 86, 0 }, \
    { 85, 74 }, \
    { 87, 9 }, \
    { 0, 0 }, \
    { 86, 15 }, \
    { 81, 88 }, \
    { 85, 20 }, \
    { 84, 24 }, \
    { 80, 99 }, \
    { 83, 42 }, \
    { 82, 0 }, \
    { 80, 0 }, \
    { 83, 0 }, \
    { 86, 122 }, \
    { 86, 111 }, \
    { 0, 0 }, \
    { 84, 66 }, \
    { 85, 90 }, \
    { 87, 0 }, \
    { 83, 72 }, \
    { 87, 17 }, \
    { 84, 86 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 84, 106 }, \
    { 86, 75 }, \
    { 85, 0 }, \
    { 81, 0 }, \
    { 86, 87 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 85, 38 }, \
    { 84, 0 }, \
    { 86, 30 }, \
    { 86, 45 }, \
    { 84, 45 }, \
    { 86, 99 }, \
    { 86, 60 }, \
    { 85, 56 } }

#define THING_FIRST_PIC PIC_THING_02
/* The numbers of the pictures of things and people, in the order of pics.h. */
#define THING_NUMBERS { 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x45, 0x46, 0x47, 0x48, 0x50, 0x51, 0x5a, 0x5b, 0x5c, 0x5d, 0x5e }

#endif
