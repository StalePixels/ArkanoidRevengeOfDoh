/* The screens with letters: the story, the high scores and the name of a player.
 * All texts are in the original's data. */
#include <stdint.h>
#include <arch/zxn.h>

#include "view/view.h"
#include "tune/tune.h"

#define SCORES 5
#define LINE   20                       /* name at 0, round at 9, score at 13, 0xFF */
BANK_ARRAY(uint8_t, table, (SCORES + 1) * LINE);
static uint8_t cheat;

void scores_start(void)
{
    uint8_t n;

    for (n = 0; n != (SCORES + 1) * LINE; ++n)
        table[n] = orig8(O_TEXT_SCORES + n);
    for (n = 0; n != 6; ++n)
        best[n] = orig8(0x7C3D + n);
}

static uint8_t any_key(void) { return row_read(0); }

static void letter(uint8_t x, uint8_t y, uint8_t a)
{
    if (a != ' ')
        letter_draw(x, y, a, RAMP_WHITE);
}

static void blank_screen(void)
{
    sprites_hide();
    screen_hidden();
    box_fill(0, 0, 256, 192, BLACK);
}

static void blank_show(void)
{
    ground_off();
    ZXN_WRITE_REG(REG_LAYER_2_OFFSET_Y, 0);
    screen_show();
    letters_colours();
}

/* Rows 1 to 22 of the screen show. A line of the text appears under them, and all go
 * up. Layer 2 scrolls, so no pixel is moved: s is the line that is at the top. */
void *text_run(void *address)
{
    uint16_t a = (uint16_t)address;
    uint8_t s = 0, x, y, v, n, wait = 0;

    while (any_key())
        ;
    tune(TUNE_TEXT);
    blank_screen();
    blank_show();
    ZXN_WRITE_REG(REG_CLIP_WINDOW_CONTROL, 1);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_LAYER_2, 0);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_LAYER_2, 255);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_LAYER_2, 8);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_LAYER_2, 183);
    for (; (v = orig8(a)) != 0xFF; ++a) {
        x = v << 3;
        y = s < 8 ? s + 184 : s - 8;
        while ((v = orig8(++a)) != 0) {
            letter(x, y, v);
            x += 8;
        }
        for (n = orig8(++a); n; --n) {
            frames_wait(2);
            wait += 107;                /* 2.42 frames for a line, as the original needs */
            if (wait < 107)
                frames_wait(1);
            v = s;
            if (++s == 192)
                s = 0;
            ZXN_WRITE_REG(REG_LAYER_2_OFFSET_Y, s);
            box_fill(0, v, 256, 1, BLACK);
            if (any_key())
                goto out;
        }
    }
out:
    tune(TUNE_START);                   /* the original starts it here, and again with the bat */
    blank_screen();
    blank_show();
    ZXN_WRITE_REG(REG_CLIP_WINDOW_CONTROL, 1);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_LAYER_2, 0);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_LAYER_2, 255);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_LAYER_2, 0);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_LAYER_2, 191);
    return 0;
}

/* The place of this score in the table, or SCORES. */
static uint8_t score_place(void)
{
    uint8_t n, k, mine;
    const uint8_t *p;

    for (n = 0; n != SCORES; ++n) {
        p = table + n * LINE + 13;
        for (k = 0; k != 6; ++k) {
            mine = score[k >> 1];
            mine = '0' + (k & 1 ? mine & 15 : mine >> 4);
            if (mine > p[k])
                return n;
            if (mine < p[k])
                break;
        }
    }
    return SCORES;
}

/* The first letter of the name that was there stays until the player changes it. */
static void score_add(uint8_t n)
{
    uint8_t k = (SCORES + 1) * LINE - 1, first = n * LINE, r = round_, tens = 0;
    uint8_t *p = table + first;

    for (; k >= first + LINE; --k)
        table[k] = table[k - LINE];
    for (k = 1; k != 10; ++k)
        p[k] = ' ';
    for (; r >= 10; r -= 10)
        ++tens;
    p[10] = '0' + r;
    if (tens)
        p[9] = '0' + tens;
    for (k = 0; k != 6; ++k) {
        r = score[k >> 1];
        p[13 + k] = '0' + (k & 1 ? r & 15 : r >> 4);
    }
}

static void line_draw(uint8_t y, uint8_t n)
{
    uint8_t k, x = 48;
    const uint8_t *p = table + n * LINE;

    for (k = 0; p[k] != 0xFF && k != LINE; ++k, x += 8)
        letter(x, y, p[k]);
}

/* A letter of the name: the right half of the lowest row goes on, the left half goes
 * back, the middle rows take the next place. */
static void name_give(uint8_t n)
{
    uint8_t *p = table + n * LINE;
    uint8_t x = 48, y = 96 + (n << 4), left = 6;

    for (;;) {
        frames_wait(18);
        if (row_read(0x7F))
            *p = (*p + 1 & 31) + 64;
        else if (row_read(0xFE))
            *p = (*p - 1 & 31) + 64;
        else if (row_read(0xBD)) {
            if (!--left)
                break;
            ++p;
            x += 8;
            *p = 'A';
        } else
            continue;
        box_fill(x, y, 8, 8, BLACK);
        letter(x, y, *p);
    }
    while (any_key())
        tick_wait();
    for (left = 0, p = table + n * LINE; p[left] == orig8(O_TEXT_NAME + left); )
        if (++left == 6) {
            cheat = 1;
            break;
        }
}

void *scores_run(void)
{
    uint8_t n, k, place = score_place();

    if (place != SCORES)
        score_add(place);
    blank_screen();
    pic_draw(PIC_PANEL_LOGO, 96, 24);
    for (n = 0; (k = orig8(O_TEXT_HEADS + n)) != 0xFF && n != 32; ++n)
        letter(48 + (n << 3), 72, k);
    for (n = 0; n != SCORES; ++n)
        line_draw(96 + (n << 4), n);
    blank_show();
    tune(TUNE_SCORES);
    if (place != SCORES)
        name_give(place);
    while (!any_key())
        tick_wait();
    for (n = 0; n != 5; ++n)
        best[n] = table[13 + n];
    again = 0;
    if (!cheat)
        return 0;
    blank_screen();
    for (n = 0; (k = orig8(O_TEXT_CHEAT + n)) != 0xFF && n != 32; ++n)
        letter(72 + (n << 3), 88, k);
    blank_show();
    n = 0;
    do {
        frames_wait(1);
        if (row_read(0x7F) & 1) {
            again = 1;
            break;
        }
    } while (--n);
    return 0;
}
