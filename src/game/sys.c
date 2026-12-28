/* Main memory: the interrupt, the keys, and what the rules need. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "sprite/sprite.h"
#include "game/game.h"
#include "tune/tune.h"

volatile uint8_t ticks;
uint8_t hz60, again;
uint8_t sprite_bytes[SPRITES_MAX * 5];
volatile uint8_t sprite_n, sprites_ready;

static uint8_t vectors[64];
static volatile uint8_t effect_next, tune_next;
#define TUNE_NONE 0xFE
#define TUNE_STOP 0xFF

/* ---- the original's bytes ---- */

/* The game is in RAM as the disk has it. The original moves 0xB14C and up to
 * 0x5B80 when it starts. */
uint8_t orig8(uint16_t a)
{
    if (a < 0x7F5C)
        a += 0xB14C - 0x5B80;
    a -= 0x7C00;
    ZXN_WRITE_MMU3(DATA_GAME + (uint8_t)(a >> 13));
    return *SP_PTR(WIN_FROM + (a & 0x1FFF));
}

/* ---- keys and chance ---- */

uint8_t row_read(uint8_t high) { return (uint8_t)~z80_inp((uint16_t)high << 8 | 0xFE) & 0x1F; }

uint8_t keys_read(void)
{
    uint8_t top = row_read(0xF7), k = 0;

    if (top & 0x10)
        k = KEY_FIRE;
    if (top & 1)
        k |= KEY_LEFT;
    if (top & 2)
        k |= KEY_RIGHT;
    if (row_read(0x7F))
        ++k;                    /* with 2 down as well this is left, as in the original */
    if (row_read(0xFE))
        k |= KEY_LEFT;
    if (row_read(0xBD))
        k |= KEY_FIRE;
    return k;
}

/* The original takes the refresh register, which its own code sets to 0 at each
 * pass. Here the time of the call goes in too. */
uint8_t chance(void)
{
    static uint16_t v = 0x5A17;

    v ^= v << 7;
    v ^= v >> 9;
    v ^= v << 8;
    v += ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L);
    return (uint8_t)(v >> 8) ^ (uint8_t)v;
}

/* ---- sound ---- */

void effect(uint8_t n) { effect_next = n; }
void tune(uint8_t n) { tune_next = n; }

static void sound(void)
{
    uint8_t old6 = ZXN_READ_MMU6(), old7 = ZXN_READ_MMU7();

    ZXN_WRITE_MMU6(PAGE_TUNE);
    ZXN_WRITE_MMU7(DATA_MUSIC);
    if (tune_next == TUNE_STOP)
        tune_silence();
    else if (tune_next != TUNE_NONE)
        tune_play(tune_next);
    tune_next = TUNE_NONE;
    if (effect_next) {
        tune_effect(effect_next);
        effect_next = 0;
    }
    tune_step();
    ZXN_WRITE_MMU6(old6);
    ZXN_WRITE_MMU7(old7);
}

/* ---- the frame interrupt ---- */

static void sprites_send(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld bc,0x303B
    xor a,a
    out (c),a
    ld a,(_sprite_n)
    or a,a
    ret z
    ld hl,_sprite_bytes
    ld d,a
    ld c,0x57
sprites_send_one:
    outi
    outi
    outi
    outi
    outi
    dec d
    jr nz,sprites_send_one
    ret
__endasm;
}
/* The same in C:
static void sprites_send(void)
{
    uint8_t n = sprite_n, k;
    const uint8_t *p = sprite_bytes;

    IO_SPRITE_SLOT = 0;
    for (; n; --n)
        for (k = 5; k; --k)
            IO_SPRITE_ATTRIBUTE = *p++;
}
 */

static void frame(void)
{
    static uint8_t sixth;

    if (sprites_ready) {
        sprites_send();
        sprites_ready = 0;
    }
    ++ticks;
    if (hz60 && ++sixth == 6)
        sixth = 0;              /* 50 steps in a second */
    else
        sound();
}

void tick_wait(void)
{
    uint8_t t = ticks;

    while (t == ticks)
        intrinsic_halt();
}

void frames_wait(uint8_t n)
{
    uint8_t fifth = 5;

    for (; n; --n) {
        tick_wait();
        if (hz60 && !--fifth) {
            fifth = 5;
            tick_wait();
        }
    }
}

void sprites_hide(void)
{
    uint16_t n;

    while (sprites_ready)
        ;
    for (n = 0; n != SPRITES_MAX * 5; ++n)
        sprite_bytes[n] = n % 5 == 3 ? 0x40 : 0;
    sprite_n = SPRITES_MAX;
    sprites_ready = 1;
    tick_wait();
}

void sys_start(void)
{
    uint8_t *table = vectors + (0x20 - ((uint8_t)(uint16_t)vectors & 0x1F));

    hz60 = sp_video_is_60hz();
    tune_next = TUNE_STOP;
    sp_spr_transparency_set(PIC_TRANSPARENT);
    sp_spr_clip_set(0, 255, 0, 191);
    /* The sprite with the lowest number is on top. */
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | RSLS_LAYER_PRIORITY_SLU | 0x40);
    sp_irq_im2_on(table, frame);
}
