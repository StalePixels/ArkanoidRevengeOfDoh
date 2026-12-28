/* A player for the original's tunes and effects. docs/map.md has the format. */
#include "tune/tune.h"

#define M_TUNES   0xCD11
#define M_NOTES   0xC987
#define M_EFFECTS 0xCF97
#define M_VOICE   0xCFB5          /* the voice of each effect. The one of 14 is after the table's end */

#define VOICES 3
#define DEPTH  4

enum { V_IDLE, V_UP, V_DOWN, V_HOLD, V_OUT, V_CUT };    /* what a volume does */

typedef struct {
    /* What sounds now: 15 bytes for the pitch, its first period, 9 for the volume */
    uint8_t pitch[15];
    uint16_t base;
    uint8_t volume[9];          /* 4 is the volume now, 5 its aim, 6 its step, 7 how long */
    uint8_t volume_wait, stage;
    uint8_t part, count;        /* of the pitch */
    uint16_t slide, period;
    uint8_t pitch_wait;
    /* What the next note takes */
    uint8_t next_pitch[15], next_volume[9];
    uint16_t next_base;
    uint16_t times;             /* where the table of times is */
    /* The tune */
    uint16_t at;
    uint8_t wait, held, ended, depth;
    uint16_t back[DEPTH];
    uint8_t again[DEPTH];
} voice_t;

static voice_t voices[VOICES];
static uint8_t mixer = 0x38, wanted;

#ifndef TUNE_TEST
#include <arch/zxn.h>
#include <z80.h>
static void ay(uint8_t reg, uint8_t value)
{
    z80_outp(0xFFFD, reg);
    z80_outp(0xBFFD, value);
}
#endif

static uint16_t word(uint16_t a) { return MUSIC(a) | (uint16_t)MUSIC(a + 1) << 8; }

static void take(uint8_t *to, uint16_t from, uint8_t n)
{
    do
        *to++ = MUSIC(from++);
    while (--n);
}

static uint16_t slide_of(const voice_t *v, uint8_t part)
{
    const uint8_t *p = v->pitch + 4 + (part << 1);

    return p[0] | (uint16_t)p[1] << 8;
}

/* A sound starts on a voice. noises has the bits of the mixer that it wants. */
static void sound_start(voice_t *v, uint8_t n, uint8_t noises)
{
    uint8_t mask = 9 << n;

    v->volume_wait = v->volume[8];
    v->stage = V_UP;
    v->part = 4;
    v->count = v->pitch[3];
    v->slide = slide_of(v, 3);
    v->period = v->base;
    v->pitch_wait = v->pitch[13];
    mixer = (uint8_t)(~mask & mixer & 0x3F) | (mask & noises);
    ay(7, mixer);
}

static void volume_step(voice_t *v)
{
    uint8_t *q = v->volume, now;

    if (--v->volume_wait)
        return;
    v->volume_wait = q[8];
    now = q[4];
    switch (v->stage) {
    case V_UP:
        now += q[6];
        if (now >= q[5]) {
            q[6] = q[0];
            now = q[5];
            v->stage = V_DOWN;
        }
        break;
    case V_DOWN:
        q[5] = q[3];
        now -= q[6];
        if (now < q[5]) {
            now = q[3];
            v->stage = V_HOLD;
        }
        break;
    case V_HOLD:
        break;
    case V_OUT:
        q[4] = now - q[6];
        if (now < q[6]) {
            q[4] = 0;
            v->stage = V_IDLE;
        }
        return;
    case V_CUT:
        q[4] = 0;
        v->stage = V_IDLE;
        return;
    default:
        return;
    }
    if (!--q[7]) {
        q[6] = q[1];
        q[7] = q[2];
        now = q[3];
        v->stage = V_OUT;
    }
    q[4] = now;
}

static void pitch_step(voice_t *v)
{
    uint8_t *p = v->pitch;

    if (p[12] && --p[12])
        return;
    if (--v->pitch_wait)
        return;
    v->pitch_wait = p[13];
    if (!v->count)
        return;
    v->period += v->slide;
    if (--v->count)
        return;
    if (v->part)
        --v->part;
    else {
        v->part = 3;
        if (!p[14])
            return;
        if (p[14] & 0x80)
            v->period = v->base;
    }
    v->count = p[v->part];
    v->slide = slide_of(v, v->part);
}

/* The next note of a voice. Returns 1 when a sound starts. */
static uint8_t note_next(voice_t *v)
{
    uint8_t op, n;
    uint16_t at = v->at, a;

    if (--v->wait)
        return 0;
    for (;;) {
        op = MUSIC(at);
        ++at;
        if (op < 0x80)
            break;
        switch (op) {
        case 0x80:
            v->ended = 1;
            v->at = at;
            return 0;
        case 0x82:
            at = v->back[--v->depth];
            continue;
        case 0x92:
            v->again[v->depth] = MUSIC(at);
            ++at;
            v->back[v->depth++] = at;
            continue;
        case 0x94:
            n = v->depth - 1;
            if (--v->again[n])
                at = v->back[n];
            else
                v->depth = n;
            continue;
        }
        a = word(at);
        at += 2;
        switch (op) {
        case 0x84:
            v->back[v->depth++] = at;
            at = a;
            break;
        case 0x86:
            at = a;
            break;
        case 0x88:
            take(v->next_pitch, a, 15);
            break;
        case 0x8A:
            take(v->next_volume, a, 9);
            break;
        case 0x8E:
            v->times = a;
            break;
        }
    }
    n = MUSIC(at);
    v->at = at + 1;
    v->wait = n ? MUSIC(v->times + n - 1) : 0;
    if (op == 0x68)
        return 0;
    if (op > 0x68) {
        v->stage = V_CUT;
        return 0;
    }
    v->next_base = word(M_NOTES + (op << 1));
    return 1;
}

static void effect_start(void)
{
    uint8_t n = MUSIC(M_VOICE + wanted) & 3;
    voice_t *v = &voices[n];
    uint16_t a = word(M_EFFECTS + (wanted << 1));

    wanted = 0;
    v->held = MUSIC(a);
    take(v->pitch, word(a + 2), 15);
    v->base = word(a + 4);
    take(v->volume, word(a + 6), 9);
    sound_start(v, n, MUSIC(a + 1));
    ay(6, MUSIC(a + 8));
}

void tune_step(void)
{
    voice_t *v = voices;
    uint8_t n, k, starts = 0;

    for (n = 0; n != VOICES; ++n, ++v) {
        volume_step(v);
        ay(8 + n, v->volume[4] >> 3);
        pitch_step(v);
        ay(n << 1, (uint8_t)v->period);
        ay((n << 1) + 1, (uint8_t)(v->period >> 8));
        starts = 0;
        if (v->ended)
            continue;
        starts = note_next(v);
        if (v->held) {                  /* an effect has this voice */
            --v->held;
            starts = 0;
        } else if (starts) {
            for (k = 0; k != 15; ++k)
                v->pitch[k] = v->next_pitch[k];
            v->base = v->next_base;
            for (k = 0; k != 9; ++k)
                v->volume[k] = v->next_volume[k];
            sound_start(v, n, 0x38);
        }
    }
    /* When the last voice starts a note, an effect waits for the next step. */
    if (wanted && !starts)
        effect_start();
}

void tune_play(uint8_t n)
{
    voice_t *v = voices;
    uint8_t k;

    for (k = 0; k != VOICES; ++k, ++v) {
        v->at = word(M_TUNES + (n << 3) + (k << 1));
        v->wait = 1;
        v->held = v->ended = v->depth = 0;
    }
}

void tune_effect(uint8_t n) { wanted = n; }

void tune_silence(void)
{
    uint8_t n;

    for (n = 0; n != VOICES; ++n) {
        voices[n].ended = 1;
        voices[n].stage = V_IDLE;
        voices[n].volume[4] = 0;
        ay(8 + n, 0);
    }
    wanted = 0;
}
