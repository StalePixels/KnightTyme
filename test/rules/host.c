/* The rules on this computer. Reads cases from stdin and writes what each one did.
 * A case: "case SEED KIND", then lines "ADDRESS VALUE" for bytes of the original's state,
 * then "go". KIND is "command CHOICES", "tick N" or "walk KEYS". Built and run by rules.py. */
#include <setjmp.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"

static uint8_t mem[8][65536];
static uint8_t win[36][8];
static uint8_t open_n;
static uint32_t seed;
static jmp_buf back;
static int frames, limit;
static const char *aim;                 /* the first choices of a case, with commas; -1 is the last line */
static const char *script;

uint8_t rd(uint8_t bank, uint16_t a) { return mem[bank][a]; }
void wr(uint8_t bank, uint16_t a, uint8_t v) { mem[bank][a] = v; }
void stop(uint8_t why) { longjmp(back, why); }

void glue(void);

static uint8_t *place(int a)
{
    if (a >= 0x61B4 && a < 0x63D0)
        return (uint8_t *)&game + (a - 0x61B4);
    if (a >= 0x64AE && a < 0x64AE + ROOMS)
        return more.been + (a - 0x64AE);
    if (a >= 0x97D5 && a < 0x9839)
        return &more.exits[0][0] + (a - 0x97D5);
    switch (a) {
    case 0x5C94: return &more.planet;
    case 0x5C95: return &more.room;
    case 0x6445: return &more.score;
    case 0x644A: return &more.escaped;
    case 0x644B: return &more.doors;
    case 0x647B: return &more.help;
    case 0x6490: return &more.deeds;
    case 0x648F: return &more.oracle;
    case 0x6481: return &more.days;
    case 0x6482: return &more.fifths;
    case 0x6483: return &more.seconds;
    case 0x6484: return &more.ticks;
    case 0x647F: return &more.walker;
    case 0x646B: return &more.burn;
    case 0x6487: return &more.edge;
    case 0x9B8A: case 0x9B8E: case 0x9B92: return more.meals + ((a - 0x9B8A) >> 2);
    }
    fprintf(stderr, "no place for %04x\n", a);
    exit(1);
}

static void dump(void)
{
    static const int one[] = { 0x5C94, 0x5C95, 0x6445, 0x644A, 0x644B, 0x647B, 0x6490, 0x648F, 0x6481, 0x646B,
        0x6482, 0x6483, 0x6484, 0x647F, 0x9B8A, 0x9B8E, 0x9B92 };
    unsigned i;
    int a;

    printf("state ");
    for (a = 0x61B4; a < 0x63D0; ++a)
        printf("%02x", a == 0x6246 || a == 0x6247 ? 0 : *place(a));
    for (a = 0x64AE; a < 0x64AE + ROOMS; ++a)
        printf("%02x", *place(a));
    for (a = 0x97D5; a < 0x9839; ++a)
        printf("%02x", *place(a));
    for (i = 0; i != sizeof one / sizeof *one; ++i)
        printf("%02x", *place(one[i]));
    printf("\n");
}

uint8_t keys_now(void)
{
    static const char names[] = "LRUDF";
    uint8_t k = 0;
    const char *p = strchr(names, script[frames / 8 % strlen(script)]);

    if (p && *p)
        k = 1 << (p - names);
    return script[frames / 8 % strlen(script)] == 'l' ? 5 : script[frames / 8 % strlen(script)] == 'r' ? 6 : k;
}

void show_step(void)
{
    printf("at %d %d %d\n", more.room, game.x, game.y);
    if (++frames == limit)
        longjmp(back, 9);
}

static void room_solid(void)
{
    static uint8_t rooms[ROOMS][768];
    static int have;
    FILE *f;

    if (!have) {
        f = fopen(getenv("KNIGHT_SOLIDS"), "rb");
        if (!f || fread(rooms, sizeof rooms, 1, f) != 1)
            exit(2);
        fclose(f);
        have = 1;
    }
    memcpy(solid, rooms[more.room], 768);
}

void show_room(void) { more.in_window = 0; room_solid(); }
void show_wait(uint8_t n) { (void)n; }
void show_leaving(void) {}
void show_panel(void) {}
void show_keys(void) {}
static void opened(uint8_t n) { open_n = n; more.in_window = 1; printf("window %d %d %d\n", n, win[n][2], win[n][3]); }
void window(uint8_t n) { opened(n); }
void menu(uint8_t n) { opened(n); }
void window_lines(uint8_t n, uint8_t lines) { win[n][3] = win[n][2] + lines; }
void window_set(uint8_t n, uint8_t field, uint8_t v) { win[n][field] = v; }
void text(uint8_t bank, uint16_t a) { printf("text %d %04x\n", a < 0xC000 ? 0 : bank, a); }

void text_nth(uint8_t bank, uint16_t a, uint8_t n)
{
    while (n)
        if (!rd(bank, a++))
            --n;
    text(bank, a);
}

uint8_t pick(void)
{
    uint8_t lines = win[open_n][3] - win[open_n][2] - 2 - win[open_n][6], n;

    seed = (seed * 1103515245u + 12345u) & 0x7FFFFFFF;
    n = (seed >> 16) % lines;
    if (*aim) {
        int v = atoi(aim);

        if (v != 99)
            n = (v < 0 ? v + lines : v) % lines;
        aim = strchr(aim, ',') ? strchr(aim, ',') + 1 : "";
    }
    printf("pick %d of %d\n", n, lines);
    return n;
}

void press_fire(void) { printf("wait\n"); }
void command_new(void) { opened(1); text(6, 0xC357); }
void command_text(uint8_t bank, uint16_t a) { text(bank, a); }
void command_nth(uint8_t bank, uint16_t a, uint8_t n) { text_nth(bank, a, n); }
void number(uint8_t bank, uint16_t a, uint8_t n) { printf("number %d %04x %d\n", bank, a, n); }
uint8_t inner_x(void) { return 0; }
uint8_t inner_y(void) { return 0; }
void picture_person(uint8_t n, uint8_t x, uint8_t y) { (void)n; (void)x; (void)y; }
void picture_thing(uint8_t n, uint8_t x, uint8_t y) { (void)n; (void)x; (void)y; }
void picture_scenery(uint8_t n, uint8_t x, uint8_t y, uint8_t f) { (void)n; (void)x; (void)y; (void)f; }
void screen_whole(uint8_t n) { (void)n; }
void screen_back(void) {}
void face(uint8_t planet) { (void)planet; opened(33); }
void flight(uint8_t a, uint8_t b, uint8_t c) { (void)a; (void)b; (void)c; }
void flight_step(uint8_t n) { (void)n; }
void flight_arrive(uint8_t n) { (void)n; }
void flight_end(void) {}
void beam(void) {}
void magic(void) {}
uint8_t options(void) { return 0; }
void sound(uint8_t n) { (void)n; }

void reels(uint8_t *d)
{
    int i;

    for (i = 0; i != 3; ++i) {
        seed = (seed * 1103515245u + 12345u) & 0x7FFFFFFF;
        d[i] = '0' + (seed >> 16) % 10;
    }
    if (seed & 0x1000) {
        d[0] = getenv("KNIGHT_REELS")[more.planet * 3];
        d[1] = getenv("KNIGHT_REELS")[more.planet * 3 + 1];
        d[2] = getenv("KNIGHT_REELS")[more.planet * 3 + 2];
    }
    printf("reels %c%c%c\n", d[0], d[1], d[2]);
}

static void load(int bank, int offset, int length, int address)
{
    FILE *f = fopen(getenv("KNIGHT_TAPE"), "rb");

    if (!f || fseek(f, offset, SEEK_SET) || fread(mem[bank] + address, length, 1, f) != 1)
        exit(2);
    fclose(f);
}

int main(void)
{
    char line[256], kind[16], arg[200];
    unsigned a, v;
    int n, why;

    setvbuf(stdout, 0, _IOFBF, 1 << 20);
    while (fgets(line, sizeof line, stdin)) {
        arg[0] = 0;
        if (sscanf(line, "case %u %15s %199s", &seed, kind, arg) < 2)
            exit(3);
        load(0, 80051, 39296, 0x6680);
        load(4, 47233, 16384, 0xC000);
        load(6, 30824, 16384, 0xC000);
        memcpy(win, mem[0] + 0x984A, sizeof win);
        rules_boot();
        rules_new();
        rules_enter();
        more.steps = 3;
        while (fgets(line, sizeof line, stdin) && sscanf(line, "%x %x", &a, &v) == 2)
            *place(a) = v;
        fflush(stdout);
        printf("case\n");
        room_solid();
        frames = 0;
        why = setjmp(back);
        if (!why) {
            aim = arg;
            if (!strcmp(kind, "command"))
                rules_command();
            else if (!strcmp(kind, "tick"))
                for (n = atoi(arg); n; --n)
                    rules_tick();
            else {
                script = arg;
                limit = 400;
                rules_enter();
                for (;;)
                    rules_pass();
            }
        }
        if (why == 1 && !strcmp(kind, "command"))
            glue();                     /* before the room is drawn again */
        printf("stop %d\n", why ? why : 1);
        /* The original draws the room again after a command, and after the end of a game in these tests. */
        if (!strcmp(kind, "command") && !setjmp(back))
            rules_enter();
        dump();
    }
    return 0;
}
