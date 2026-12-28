/* Runs src/rules/ on this computer with the keys and the random numbers of a log of
 * the original, and writes its state at each pass in the form of that log.
 * usage: host MEMORY LIST LOG OUT [RAW] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rules/rules.h"

static uint8_t memory[65536];
static FILE *in, *out;
static char line[8192];
static int queue_k[8], nk, queue_r[4096], nr, at_r;
static int missed;

uint8_t orig8(uint16_t a) { return memory[a]; }
void effect(uint8_t n) { (void)n; }
uint8_t keys_read(void) { return nk ? (uint8_t)queue_k[0] : 0; }
uint8_t chance(void)
{
    if (at_r == nr) {
        missed = 1;
        return 0;
    }
    return (uint8_t)queue_r[at_r++];
}

/* The state as src/rules/state.c has it, for the test on the Next. */
static FILE *raw;
static void raw_state(void)
{
    static const struct { const void *p; unsigned n; } all[] = {
        { balls, sizeof balls }, { movers, sizeof movers }, { shots, sizeof shots }, { pills, sizeof pills }, { cells, sizeof cells }, { bricks, sizeof bricks }, { looks, sizeof looks },
        { &aliens_n, 1 }, { &movers_n, 1 }, { &bat_x, 1 }, { &bat_w, 1 }, { &bat_pic, 1 }, { &bat_gap, 1 }, { &bat_has, 1 }, { &ghost_x, 1 }, { &game_has, 1 }, { &boss, 1 },
        { &hits_left, 1 }, { &speed, 1 }, { &hold, 1 }, { &lives, 1 }, { score, 3 }, { &door, 1 }, { &mouth, 1 }, { &boss_colour, 1 }, { &shines_n, 1 }, { &backs_n, 1 }, { &combo, 1 } };
    unsigned i, k;

    if (!raw) return;
    for (i = 0; i < sizeof all / sizeof *all; ++i)
        for (k = 0; k < all[i].n; ++k) fprintf(raw, "%02x", ((const uint8_t *)all[i].p)[k]);
    for (i = 0; i < ALIENS; ++i)
        for (k = 0; k < 8; ++k) fprintf(raw, "%02x", ((const uint8_t *)&aliens[i])[k]);
    fputc('\n', raw);
}

static uint8_t flat[65536];
static void w(uint16_t a, uint8_t v) { flat[a] = v; }
static void w16(uint16_t a, uint16_t v) { w(a, (uint8_t)v); w(a + 1, (uint8_t)(v >> 8)); }

static void state(int n)
{
    static const uint16_t ranges[][2] = { { 0x5800, 0x5aff }, { 0x7c3a, 0x7c3c }, { 0x7fa9, 0x7fa9 }, { 0x9b74, 0x9c23 }, { 0x9c24, 0x9cd5 }, { 0x9d17, 0x9e6a },
        { 0xa000, 0xa0bf }, { 0xa0d0, 0xa0d9 }, { 0xa100, 0xa145 }, { 0x7808, 0x7809 }, { 0x8471, 0x8471 }, { 0x8b57, 0x8b59 }, { 0x8e14, 0x8e14 } };
    static const uint8_t look[3] = { 0xc5, 0xd5, 0xf5 };
    int i, a;

    memcpy(flat + 0x5800, cells, CELLS);
    memcpy(flat + 0x7c3a, score, 3);
    w(0x7fa9, lives);
    for (i = 0; i < BRICKS; ++i)
        w(0x9b74 + i, look[looks[i]]);
    w(0x9c24, aliens_n); w(0x9c25, aliens_kind);
    memcpy(flat + 0x9c26, bricks, BRICKS);
    memset(flat + 0x9d17, 0, 0x9e45 - 0x9d17);
    for (i = 0; i < shines_n; ++i) { w(0x9d17 + 2 * i, (uint8_t)((0x5800 + shines[i]) >> 8)); w(0x9d18 + 2 * i, (uint8_t)shines[i]); }
    w16(0x9ddf, (uint16_t)(0x9d17 + 2 * shines_n));
    for (i = 0; i < backs_n; ++i) { w(0x9de1 + 5 * i, backs[i].wait); w16((uint16_t)(0x9de2 + 5 * i), 0x9c26 + backs[i].brick); w16((uint16_t)(0x9de4 + 5 * i), 0x5800 + backs[i].cell); }
    w16(0x9e45, (uint16_t)(0x9de1 + 5 * backs_n));
    w(0x9e47, bat_has); w(0x9e48, game_has); w(0x9e49, boss); w(0x9e4a, hold); w(0x9e4b, bat_dx); w(0x9e4e, speed);
    w(0x9e4f, dark); w(0x9e50, light); w(0x9e54, combo); w(0x9e55, keys); w(0x9e56, bat_gap); w(0x9e57, bat_w); w(0x9e58, bat_x);
    w(0x9e59, ghost_x); w(0x9e5a, movers_n); w(0x9e5b, fire_wait); w(0x9e5c, spread); w(0x9e5d, bat_step);
    w(0x9e5e, pill_next ? 0xd5 : 0xd0); w(0x9e60, exit_light); w(0x9e65, hits_left); w(0x9e66, round_); w(0x9e67, door); w(0x9e68, door_x);
    w16(0x9e69, timer);
    memcpy(flat + 0xa000, balls, 96);
    memcpy(flat + 0xa060, movers, 24);
    for (i = 0; i < SHOTS; ++i) memcpy(flat + 0xa078 + 6 * i, &shots[i], 3);
    for (i = 0; i < PILLS; ++i) {
        a = 0xa0d0 + 5 * i;
        w(a, pills[i].type);
        w(a + 1, (uint8_t)((pills[i].y & 0x38) << 2 | pills[i].x >> 3));
        w(a + 2, 0x40 | (pills[i].y >> 6) << 3 | (pills[i].y & 7));
    }
    for (i = 0; i < ALIENS; ++i) {
        a = 0xa100 + 10 * i;
        memcpy(flat + a, &aliens[i], 8);
        if (boss == BOSS_DOH) { w(a + 8, aliens[i].at >> 8); w(a + 9, (uint8_t)aliens[i].at); }
        else if (!aliens[i].at) w16(a + 8, 0);      /* it did not look yet */
        else { w(a + 8, (uint8_t)((0x5800 + aliens[i].at) >> 8)); w(a + 9, (uint8_t)aliens[i].at); }
    }
    w(0x7808, mouth_wait); w(0x7809, mouth); w(0x8471, boss_colour); w(0x8b57, resize_wait); w16(0x8b58, resize_at); w(0x8e14, fire_rate);
    fprintf(out, "P %d", n);
    for (i = 0; i < 13; ++i) {
        fputc(' ', out);
        for (a = ranges[i][0]; a <= ranges[i][1]; ++a) fprintf(out, "%02x", flat[a]);
    }
    fputc('\n', out);
}

/* The next pass of the log: its keys and random numbers. 0 at the end. */
static int next(void)
{
    nk = nr = at_r = 0;
    while (fgets(line, sizeof line, in)) {
        if (line[0] == 'K') queue_k[nk++ & 7] = atoi(line + 2);
        else if (line[0] == 'R') queue_r[nr++] = atoi(line + 2);
        else if (line[0] == 'P') return 1;
        else return 0;
    }
    return 0;
}

int main(int argc, char **argv)
{
    int n = 0, i, k, more, r = PASS_ON, at_pass[64], what[64], arg[64], events = 0, side = 0;
    char word[16];
    long a, b;
    static const char *names[] = { "ON", "LOST", "LEFT", "WON" };
    FILE *f = fopen(argv[1], "rb");

    if (argc == 6) raw = fopen(argv[5], "w");
    if (argc < 5 || !f || fread(memory, 1, 65536, f) != 65536) return 1;
    f = fopen(argv[2], "r"); in = fopen(argv[3], "r"); out = fopen(argv[4], "w");
    if (!f || !in || !out) return 1;
    while (fgets(line, sizeof line, f)) {
        a = b = 0;
        if (sscanf(line, "%15s %ld %ld", word, &a, &b) < 1) continue;
        if (!strcmp(word, "round")) round_ = (uint8_t)(a - 1);
        else if (!strcmp(word, "side")) side = (int)a;
        else if (!strcmp(word, "at")) { next_at = (uint16_t)a; next_left = (uint8_t)b; }
        else if (!strcmp(word, "pill") || !strcmp(word, "hits")) { at_pass[events] = (int)a; what[events] = word[0]; arg[events++] = (int)b; }
    }
    lives = 4; rules_start();
    more = next();
    bat_x = side ? 0 : 0x1f;
    round_next();
    bat_new();
    for (i = 9; i > 5; --i) { bat_set((uint8_t)i); still_step(); shine_step(); }
    bat_set(2);
    bat_ready();
    shine_step(); shine_step(); shine_step();
    while (more) {
        state(n);
        raw_state();
        for (i = 0; i < events; ++i)
            if (at_pass[i] == n) {
                if (what[i] == 'h') hits_left = (uint8_t)arg[i];
                else { pills[0].type = (uint8_t)(arg[i] << 4); pills[0].x = (uint8_t)((bat_x >> 3) + 1) << 3; pills[0].y = 0x90; }
            }
        more = next();
        missed = 0;
        r = pass();
        if (missed || (at_r != nr && r == PASS_ON)) fprintf(out, "R pass %d took %d random numbers of %d\n", n, at_r, nr);
        ++n;
        if (r != PASS_ON) break;
        (void)k;
    }
    fprintf(out, "%s\n", names[r]);
    return 0;
}
