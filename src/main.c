/* Start-up, then the game: the order of its scenes, and the time. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "game/game.h"
#include "tune/tune.h"

#define VIEW    SP_BANK16(BANK_VIEW)
#define RULES   SP_BANK16(BANK_RULES)
/* The rules have results of 8 bits or none. They come back in the same registers as
 * a pointer. */
#define FN      (sp_far16_fn_t)
#define FN_N    (sp_far16_u8_fn_t)

static uint8_t part;                    /* of 256 of a pass, when it does not end with a frame */
static uint8_t last;                    /* the frame that the last picture was made for */

static uint8_t rules(void) { return (uint8_t)(uint16_t)sp_far16(FN pass, RULES); }

/* The pictures of a pass, which takes 2 frames of 1/50 second. The things go from
 * where they were to where they are now. A picture that comes late costs the one after
 * it, so the game stays on time.
 *
 * With `more`, the next pass is made while its last picture waits for its frame, and its
 * result comes back: what a pass needs is then spread over two frames. The last picture
 * is ready by then, and Layer 2 has its changes. */
static uint8_t pictures(uint8_t more)
{
    uint16_t at = part;
    uint8_t n, r = PASS_ON;

    sp_far16(view_pass, VIEW);
    do {
        n = ticks - last + 1;           /* this picture shows at the next frame */
        last += n;
        if (n > 4)
            n = 4;
        while (n--)
            at += hz60 ? 107 : 128;
        sp_far16_ptr(view_make, (void *)(at > 256 ? 256 : at), VIEW);
        if (at >= 256 && more)
            r = rules();
        while ((uint8_t)(ticks - last) & 0x80)
            intrinsic_halt();
        sp_far16(view_draw, VIEW);
    } while (at < 256);
    at -= 256;                          /* what has gone of the next pass */
    part = at > 255 ? 255 : (uint8_t)at;
    return r;
}

static void still(uint8_t frames)
{
    sp_far16(view_pass, VIEW);
    sp_far16_ptr(view_make, (void *)256, VIEW);
    tick_wait();
    sp_far16(view_draw, VIEW);
    frames_wait(frames - 1);
}

static void bat_comes(void)
{
    uint8_t n;

    sp_far16(FN bat_new, RULES);
    sp_far16(view_bat, VIEW);
    for (n = 9; n != 5; --n) {
        sp_far16_u8(FN_N bat_set, n, RULES);
        sp_far16(FN still_step, RULES);
        sp_far16(FN shine_step, RULES);
        still(4);
    }
    sp_far16_u8(FN_N bat_set, 2, RULES);
    sp_far16(FN bat_ready, RULES);
    for (n = 3; n; --n)
        sp_far16(FN shine_step, RULES);
    still(1);
    tune(TUNE_START);
    frames_wait(175);
    if (boss)
        tune(TUNE_BOSS);
    part = 0;
    last = ticks;
}

static void bat_goes(void)
{
    uint8_t n;

    effect(3);
    for (n = 6; n != 10; ++n) {
        sp_far16_u8(FN_N bat_set, n, RULES);
        sp_far16(FN still_step, RULES);
        still(5);
    }
    frames_wait(50);
    tune(TUNE_LOST);
    frames_wait(150);
}

static void boss_goes(void)
{
    uint8_t n = 8;

    do {
        frames_wait(2);
        sp_far16_u8(view_fade, --n, VIEW);
    } while (n);
    boss_fades = 0;
    last = ticks;
}

/* A round, to its end. Returns what ended it. */
static uint8_t play(void)
{
    uint8_t r;

    sp_far16(view_round, VIEW);
    for (;;) {
        bat_comes();
        r = rules();
        while (r == PASS_ON)
            if (boss_fades) {
                pictures(0);
                boss_goes();
                r = rules();
            } else
                r = pictures(1);
        pictures(0);
        if (boss_fades)
            boss_goes();
        if (r != PASS_LOST)
            return r;
        bat_goes();
        if (!--lives)
            return r;
    }
}

static void game(void)
{
    uint8_t r;

    sp_far16_u8(FN_N game_new, again, RULES);
    for (;;) {
        r = play();
        if (r != PASS_LEFT)
            break;
        part = 0;
        do {
            r = (uint8_t)(uint16_t)sp_far16(FN leave_step, RULES);
            pictures(0);
        } while (r);
        sp_far16(FN leave_points, RULES);
        sp_far16(FN round_next, RULES);
    }
    if (r == PASS_WON) {
        frames_wait(50);
        sp_far16_ptr(text_run, (void *)O_TEXT_END, VIEW);
    }
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_group(GROUP_GAME);
    load_group(GROUP_MUSIC);
    sp_far16(FN rules_start, RULES);
    sp_far16(view_start, VIEW);
    sys_start();
    for (;;) {
        sp_far16(scores_run, VIEW);
        if (!again)
            sp_far16_ptr(text_run, (void *)O_TEXT_STORY, VIEW);
        game();
    }
}
