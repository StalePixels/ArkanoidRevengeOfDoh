/* The screen of a round: Layer 2, 256 x 192, over the tilemap.
 *
 * Layer 2 has the bricks, the panel and the frame, and is transparent where the
 * ground shows. The ground is on the tilemap: 4 tiles of 8 x 8, with one part of
 * the palette for light and one for shadow. So the ground scrolls when its tiles
 * are written again, and a brick that goes is a box that turns transparent.
 */
#include <stdint.h>
#include <arch/zxn.h>

#include "palette/palette.h"
#include "view/view.h"

static uint8_t to_bank, shown_bank = L2_A;

/* ---- the tools ---- */

uint8_t *pixel_at(uint8_t x, uint8_t y)
{
    ZXN_WRITE_MMU2((to_bank << 1) + (y >> 5));
    return SP_PTR(WIN_TO) + ((uint16_t)(y & 31) << 8 | x);
}

void screen_hidden(void) { to_bank = L2_A + L2_B - shown_bank; }

void screen_show(void)
{
    shown_bank = to_bank;
    tick_wait();
    ZXN_WRITE_REG(REG_LAYER_2_RAM_PAGE, to_bank);
}

void box_fill(uint8_t x, uint8_t y, uint16_t w, uint8_t h, uint8_t colour)
{
    uint8_t *p;
    uint8_t n;

    for (; h; --h, ++y) {
        p = pixel_at(x, y);
        n = (uint8_t)w;
        do
            *p++ = colour;
        while (--n);
    }
}

/* Copies a box of w x h pixels to a screen in WIN_TO. The rows of `from` have no gaps. */
static void box_copy(uint8_t *to, const uint8_t *from, uint8_t w, uint8_t h) __naked __z88dk_callee __preserves_regs(iyl,iyh)
{
    (void)to; (void)from; (void)w; (void)h;
__asm
    pop hl
    pop de                      ; to
    ex (sp),hl                  ; from
    pop af                      ; the return address
    pop bc                      ; c = w, b = h
    push af
    ld a,b
    ld b,0
box_copy_row:
    push de
    push bc
    ldir
    pop bc
    pop de
    inc d
    dec a
    jr nz,box_copy_row
    ret
__endasm;
}
/* The same in C:
static void box_copy(uint8_t *to, const uint8_t *from, uint8_t w, uint8_t h)
{
    uint8_t n;

    for (; h; --h, to += 256 - w)
        for (n = w; n; --n)
            *to++ = *from++;
}
 */

/* The letters have the first ramp in their picture. */
void letter_draw(uint8_t x, uint8_t y, uint8_t letter, uint8_t ramp)
{
    pic_t pic;
    const uint8_t *from;
    uint8_t *to;
    uint8_t r, c, v, add = ramp - RAMP_WHITE;

    pic_get(PIC_FONT_LETTERS, &pic);
    from = SP_PTR(WIN_FROM) + pic.off + ((uint16_t)letter << 6);
    for (r = 8; r; --r, ++y) {
        to = pixel_at(x, y);
        ZXN_WRITE_MMU3(pic.page);
        for (c = 8; c; --c, ++to) {
            v = *from++;
            if (v != PIC_TRANSPARENT)
                *to = v + add;
        }
    }
}

void pic_draw(uint16_t n, uint8_t x, uint8_t y)
{
    pic_t pic;
    const uint8_t *from;
    uint8_t *to;
    uint8_t r, c;

    pic_get(n, &pic);
    from = SP_PTR(WIN_FROM) + pic.off;
    for (r = (uint8_t)pic.h; r; --r, ++y) {
        to = pixel_at(x, y);
        ZXN_WRITE_MMU3(pic.page);
        for (c = (uint8_t)pic.w; c; --c)
            *to++ = *from++;
    }
}

/* ---- colours ---- */

/* The palettes in RAM, 2 bytes for each colour. */
enum { PAL_BRICKS, PAL_BOSS, PAL_COMMON, PAL_GROUND, PALS = PAL_GROUND + 5 };
BANK_ARRAY(uint8_t, palettes, 352 + 256 + 160 + 5 * 64);
static const uint16_t pal_at_room[PALS + 1] = { 0, 352, 608, 768, 832, 896, 960, 1024, 1088 };
BANK_TABLE(uint16_t, pal_at);
static const uint8_t pal_first_room[PALS] = { 0, 0, 176, 0, 0, 0, 0, 0 };
BANK_TABLE(uint8_t, pal_first);
static const uint8_t pal_set_room[PALS] = { SET_BRICKS, SET_BOSS, SET_COMMON, SET_GROUND0, SET_GROUND1, SET_GROUND2, SET_GROUND3, SET_GROUND4 };
BANK_TABLE(uint8_t, pal_set);

/* `more` is added to red, green and blue. */
static void palette_use(uint8_t n, uint8_t select, uint8_t more)
{
    const uint8_t *p = palettes + pal_at[n];
    uint8_t count = (uint8_t)((pal_at[n + 1] - pal_at[n]) >> 1), high, low, r, g, b;

    ZXN_WRITE_REG(REG_PALETTE_CONTROL, select);
    ZXN_WRITE_REG(REG_PALETTE_INDEX, pal_first[n]);
    for (; count; --count) {
        high = *p++;
        low = *p++;
        if (more) {
            r = (high >> 5) + more;
            g = (high >> 2 & 7) + more;
            b = (high << 1 & 6) + (low & 1) + more;
            if (r > 7)
                r = 7;
            if (g > 7)
                g = 7;
            if (b > 7)
                b = 7;
            high = r << 5 | g << 2 | b >> 1;
            low = b & 1;
        }
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, high);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, low);
    }
}

void letters_colours(void) { palette_use(PAL_COMMON, RPC_SELECT_LAYER_2_PALETTE_0, 0); }

/* ---- the ground ---- */

#define MAP      0x4000                 /* of the tilemap, in WIN_TO */
#define TILES    0x4C00
#define TILE_OFF 4                      /* wholly transparent */
#define IN_SHADE 0x10

BANK_ARRAY(uint8_t, ground, 256);       /* 16 x 16 */
static uint8_t shown_scroll;

static void ground_tiles(void)
{
    const uint8_t *from;
    uint8_t *to;
    uint8_t line, x, tile;

    ZXN_WRITE_MMU2(PAGE_MAP);
    for (line = 0; line != 16; ++line) {
        from = ground + ((uint16_t)((uint8_t)(line - shown_scroll) & 15) << 4);
        for (tile = 0; tile != 2; ++tile) {
            to = SP_PTR(TILES) + ((uint16_t)((line >> 3 << 1) + tile) << 5) + ((line & 7) << 2);
            for (x = 4; x; --x) {
                *to++ = from[0] << 4 | from[1];
                from += 2;
            }
        }
    }
}

/* The cell of the ground at a cell of the rules. */
static void ground_cell(uint16_t c, uint8_t shade)
{
    uint8_t row = (uint8_t)(c >> 5), column = (uint8_t)c & 31;
    uint8_t *to;

    ZXN_WRITE_MMU2(PAGE_MAP);
    to = SP_PTR(MAP) + (uint16_t)(row + 4) * 80 + ((column + 4) << 1);
    to[0] = (row & 1) << 1 | (column & 1 ^ 1);
    to[1] = shade ? IN_SHADE : 0;
}

void ground_off(void) { ZXN_WRITE_REG(REG_TILEMAP_CONTROL, 0); }

static void ground_start(void)
{
    uint8_t *to = SP_PTR(MAP);
    uint16_t n;

    ZXN_WRITE_MMU2(PAGE_MAP);
    for (n = 40 * 32; n; --n) {
        *to++ = TILE_OFF;
        *to++ = 0;
    }
    to = SP_PTR(TILES) + TILE_OFF * 32;
    for (n = 32; n; --n)
        *to++ = 0xFF;
    ZXN_WRITE_REG(REG_TILEMAP_BASE_ADDRESS, 0);
    ZXN_WRITE_REG(REG_TILE_DEFINITIONS_BASE_ADDRESS, (TILES - MAP) >> 8);
    ZXN_WRITE_REG(REG_TILEMAP_TRANSPARENCY_INDEX, 15);
    ZXN_WRITE_REG(REG_FALLBACK_COLOR, 0);
}

/* ---- what is shown ---- */

BANK_ARRAY(uint8_t, shown_cells, CELLS);
BANK_ARRAY(uint8_t, shown_bricks, BRICKS);      /* 0 ground, else what brick_code gives */
BANK_ARRAY(uint8_t, shown_score, 3);
static uint8_t fresh;                           /* a pass was made since the last picture */
static uint8_t shown_lives, shown_door, shown_exit, shown_mouth, shown_colour;
/* Page PAGE_READY has what play draws, ready to copy: 22 ramps of bricks, then of hard
 * bricks, 16 x 8 each, then the digits, 8 x 16 each. */
#define READY_HARD   (22 * 128)
#define READY_DIGITS (44 * 128)
#define READY_CLEAR  (READY_DIGITS + 10 * 128)
#define SHINE_SILVER 128                        /* 3 ramps, from white down */
#define SHINE_GOLD   152

/* A brick as it looks: 1 + the first index of its ramp, and 1 more for a hard one. */
static uint8_t brick_code(uint8_t n, uint8_t cell)
{
    uint8_t kind = bricks[n] & 15, level, ramp = kind << 3;

    if (kind >= 12) {
        level = cell >> 3 & 7;
        if (kind == 14)
            level = level > 2 ? level - 2 : 0;
        if (level)
            ramp = (kind == 14 ? SHINE_GOLD : SHINE_SILVER) + (level > 4 ? 0 : level > 2 ? 8 : 16);
    }
    return ramp + looks[n];
}

static void brick_draw(uint8_t x, uint8_t y, uint8_t code)
{
    uint8_t *to = pixel_at(x, y);
    uint16_t from = READY_CLEAR;

    if (code) {
        from = (uint16_t)(code & 0xF8) << 4;
        if (code & 2)
            from += READY_HARD;
    }
    ZXN_WRITE_MMU3(PAGE_READY);
    box_copy(to, SP_PTR(WIN_FROM) + from, 16, 8);
}

/* The next cell, from c on, with a colour that is not the shown one. 0: none. */
static uint16_t cell_changed(uint16_t c) __naked __z88dk_fastcall __preserves_regs(iyl,iyh)
{
    (void)c;
__asm
    ex de,hl
    ld hl,768                   ; CELLS
    or a,a
    sbc hl,de                   ; how many are left
    ld b,h
    ld c,l
    ld hl,(_shown_cells)
    add hl,de
    push hl
    ld hl,_cells
    add hl,de
    pop de
    ld a,b
    or a,c
    jr z,cell_changed_none
cell_changed_next:
    ld a,(de)
    inc de
    cpi
    jr nz,cell_changed_here
    jp pe,cell_changed_next
cell_changed_none:
    ld hl,0
    ret
cell_changed_here:
    ld de,_cells + 1
    or a,a
    sbc hl,de
    ret
__endasm;
}
/* The same in C:
static uint16_t cell_changed(uint16_t c)
{
    for (; c != CELLS; ++c)
        if (cells[c] != shown_cells[c])
            return c;
    return 0;
}
 */

/* The brick at cell c, when it looks different now. */
static void brick_look(uint16_t c)
{
    uint8_t row = (uint8_t)(c >> 5) - 1, k = (30 - ((uint8_t)c & 31)) >> 1, n, code;

    n = row * COLUMNS + k;
    code = looks[n] ? brick_code(n, cells[c]) : 0;
    if (code != shown_bricks[n]) {
        shown_bricks[n] = code;
        brick_draw(0xE8 - (k << 4), (row << 3) + 8, code);
    }
}

static void cells_draw(void)
{
    uint16_t c = 32;
    uint8_t x;

    while ((c = cell_changed(c)) != 0) {
        shown_cells[c] = cells[c];
        x = (uint8_t)c & 31;
        if (x > 8 && x != 31) {
            ground_cell(c, cells[c] == dark);       /* it is under a brick too, and not seen */
            if (!boss && c < (ROWS + 1) * 32)
                brick_look(c);
        }
        ++c;
    }
}

static void digit_draw(uint8_t x, uint8_t y, uint8_t digit)
{
    const uint8_t *from = SP_PTR(WIN_FROM) + READY_DIGITS + ((uint16_t)(digit - '0') << 7);

    /* In halves: the score goes over the end of a window of 32 rows. */
    ZXN_WRITE_MMU3(PAGE_READY);
    box_copy(pixel_at(x, y), from, 8, 8);
    box_copy(pixel_at(x, y + 8), from + 64, 8, 8);
}

/* All digits, all bricks. */
static void ready_make(void)
{
    pic_t pic;
    const uint8_t *from;
    uint8_t *to = SP_PTR(WIN_TO);
    uint8_t hard, ramp, r, c, v, n;

    ZXN_WRITE_MMU2(PAGE_READY);
    pic_get(PIC_BRICK_LINES, &pic);
    ZXN_WRITE_MMU3(pic.page);
    for (hard = 16; hard != 48; hard += 16)
        for (ramp = 0; ramp != 22 * 8; ramp += 8) {
            from = SP_PTR(WIN_FROM) + pic.off + hard;
            for (r = 8; r; --r, from += 32)
                for (c = 16; c; --c)
                    *to++ = *from++ + ramp;
        }
    pic_get(PIC_FONT_LETTERS, &pic);
    ZXN_WRITE_MMU3(pic.page);
    /* One constant: of two that are added one after the other, both with a low byte of 0,
     * zsdcc leaves out one in the release build. */
    from = SP_PTR(WIN_FROM + ('0' << 6)) + pic.off;
    for (n = 10; n; --n)
        for (r = 0; r != 16; ++r) {
            v = r < 8 ? RAMP_MAGENTA + 1 + (r >> 1) : RAMP_RED + (r >> 1) - 3;
            for (c = 0; c != 8; ++c)
                *to++ = from[c] == PIC_TRANSPARENT ? BLACK : v;
            if (r & 1)
                from += 8;
        }
    for (n = 128; n; --n)
        *to++ = PIC_TRANSPARENT;
}

static void score_draw(uint8_t all)
{
    uint8_t n, x = 8, v;

    for (n = 0; n != 3; ++n, x += 16) {
        v = score[n];
        if (v == shown_score[n] && !all)
            continue;
        shown_score[n] = v;
        digit_draw(x, 56, '0' + (v >> 4));
        digit_draw(x + 8, 56, '0' + (v & 15));
    }
}

/* Lives that wait, on the ground at the lower left. */
static void lives_draw(void)
{
    pic_t pic;
    const uint8_t *from;
    uint8_t *to;
    uint8_t n, x = 72, r, c;

    if (lives == shown_lives)
        return;
    shown_lives = lives;
    box_fill(72, 186, 176, 6, PIC_TRANSPARENT);
    pic_get(PIC_PANEL_LIFE, &pic);
    for (n = 1; n < lives && n != 12; ++n, x += 16) {
        from = SP_PTR(WIN_FROM) + pic.off;
        for (r = 0; r != 6; ++r) {
            to = pixel_at(x, 186 + r);
            ZXN_WRITE_MMU3(pic.page);
            for (c = 16; c; --c)
                *to++ = *from++;
        }
    }
}

static void door_draw(void)
{
    uint8_t x = door_pic_x - 8;

    letter_draw(x, 0, door_pic, RAMP_WHITE);
    letter_draw(x + 8, 0, door_pic + 1, RAMP_WHITE);
    letter_draw(x + 16, 0, door_pic + 1, RAMP_WHITE);
    letter_draw(x + 24, 0, door_pic + 2, RAMP_WHITE);
}

static void exit_draw(void)
{
    uint8_t n, k;

    for (n = 0; n != 3; ++n) {
        k = exit_light + n;
        if (k >= 0x20)
            k += 0x46;
        letter_draw(64, 168 + (n << 3), k, RAMP_WHITE);
        letter_draw(248, 168 + (n << 3), k, RAMP_WHITE);
    }
}

static void boss_draw(void)
{
    if (boss == BOSS_FIRST)
        pic_draw(PIC_BOSS_FIRST, 120, 40);
    else
        pic_draw(PIC_BOSS_DOH, 136, 40);
    shown_mouth = 0;
    shown_colour = 0;
}

static const uint16_t mouths_room[4] = { PIC_BOSS_MOUTH0, PIC_BOSS_MOUTH1, PIC_BOSS_MOUTH2, PIC_BOSS_MOUTH3 };
BANK_TABLE(uint16_t, mouths);

static void boss_moves(void)
{
    uint8_t v = mouth;

    if (boss == BOSS_FIRST) {
        v = boss_colour > 0x43 ? boss_colour - 0x43 : 0;
        if (v != shown_colour) {
            shown_colour = v;
            palette_use(PAL_BOSS, RPC_SELECT_LAYER_2_PALETTE_0, v);
        }
        return;
    }
    v = v < 0x40 ? v >> 4 : v < 0x80 ? 3 : v < 0xA2 ? (uint8_t)~(v + 0x5D) >> 4 & 3 : 0;
    if (v != shown_mouth) {
        shown_mouth = v;
        pic_draw(mouths[v], 152, 83);
    }
}

static void frame_draw(void)
{
    uint8_t n, v;

    for (n = 0; n != 24; ++n)
        letter_draw(64 + (n << 3), 0, orig8(O_TEXT_TOP + n), RAMP_WHITE);
    for (n = 0; n != 23; ++n) {
        v = orig8(O_SIDES + n);
        letter_draw(64, 8 + (n << 3), v, RAMP_WHITE);
        letter_draw(248, 8 + (n << 3), v, RAMP_WHITE);
    }
}

/* ---- called from main memory ---- */

void *view_start(void)
{
    uint8_t n;

    /* The palettes come from the card once, by way of the palette that is not shown. */
    for (n = 0; n != PALS; ++n) {
        load_palette(pal_set[n], RPC_SELECT_LAYER_2_PALETTE_1);
        sp_pal_9bit_save(RPC_SELECT_LAYER_2_PALETTE_1, pal_first[n], palettes + pal_at[n], (uint8_t)((pal_at[n + 1] - pal_at[n]) >> 1));
    }
    load_palette(SET_SPRITES, RPC_SELECT_SPRITES_PALETTE_0);
    ready_make();
    sprites_start();
    scores_start();
    ground_start();
    return 0;
}

static const uint16_t grounds_room[5] = { PIC_GROUND_G0, PIC_GROUND_G1, PIC_GROUND_G2, PIC_GROUND_G3, PIC_GROUND_G4 };
BANK_TABLE(uint16_t, grounds);

void *view_round(void)
{
    pic_t pic;
    const uint8_t *from;
    uint8_t n = 0, g = boss ? 4 : round_ & 3;
    uint16_t c;

    sprites_hide();
    screen_hidden();
    box_fill(0, 0, 256, 192, BLACK);
    box_fill(72, 8, 176, 184, PIC_TRANSPARENT);
    pic_draw(PIC_PANEL_LOGO, 0, 9);
    pic_draw(PIC_PANEL_SCORE, 8, 31);
    pic_draw(PIC_PANEL_HI, 16, 78);
    pic_draw(PIC_PANEL_ROUND, 8, 135);
    for (n = 0; n != 6; ++n)
        digit_draw(8 + (n << 3), 104, best[n]);
    digit_draw(24, 160, '0' + (round_shown >> 4));
    digit_draw(32, 160, '0' + (round_shown & 15));
    score_draw(1);
    frame_draw();
    for (c = 0; c != CELLS; ++c)
        shown_cells[c] = ~cells[c];         /* so all of them are new */
    for (n = 0; n != BRICKS; ++n)
        shown_bricks[n] = 0;

    pic_get(grounds[g], &pic);
    ZXN_WRITE_MMU3(pic.page);
    from = SP_PTR(WIN_FROM) + pic.off;
    n = 0;
    do {
        ground[n] = *from++;
    } while (++n);
    shown_scroll = 0;
    shown_lives = 0;
    tick_wait();
    ground_off();
    ground_tiles();
    cells_draw();
    screen_show();
    palette_use(boss ? PAL_BOSS : PAL_BRICKS, RPC_SELECT_LAYER_2_PALETTE_0, 0);
    palette_use(PAL_COMMON, RPC_SELECT_LAYER_2_PALETTE_0, 0);
    palette_use(PAL_GROUND + g, RPC_SELECT_TILEMAP_PALETTE_0, 0);
    ZXN_WRITE_REG(REG_GLOBAL_TRANSPARENCY_COLOR, 0xE3);
    ZXN_WRITE_REG(REG_TILEMAP_CONTROL, 0x80);           /* on, 40 x 32, 2 bytes a cell */
    return 0;
}

void *view_bat(void)
{
    sprites_new();
    if (boss)
        boss_draw();
    frame_draw();
    shown_door = 3;
    door_pic = 3;
    shown_exit = 0;
    if (shown_scroll) {
        shown_scroll = 0;
        ground_tiles();
    }
    lives_draw();
    return 0;
}

void *view_pass(void)
{
    sprites_pass();
    fresh = 1;
    return 0;
}

void *view_make(void *part)
{
    sprites_make((uint16_t)part);
    return 0;
}

void *view_draw(void)
{
    if (!fresh)
        return 0;
    fresh = 0;
    if (boss)
        boss_moves();
    cells_draw();
    score_draw(0);
    lives_draw();
    if (door_pic != shown_door) {
        shown_door = door_pic;
        door_draw();
    }
    if (game_has & GAME_EXIT && exit_light != shown_exit) {
        shown_exit = exit_light;
        exit_draw();
    }
    if ((uint8_t)(scrolls & 15) != shown_scroll) {
        shown_scroll = scrolls & 15;
        ground_tiles();
    }
    return 0;
}

/* The original keeps the pixels that are set in 8 bytes, one for each line. Its first
 * step takes the bytes after the table, so most of the boss goes at once. */
#define O_FADE 0xF49E

void *view_fade(uint8_t n)
{
    uint8_t x = boss_fades == BOSS_FIRST ? 120 : 136, w = boss_fades == BOSS_FIRST ? 80 : 48;
    uint8_t h = boss_fades == BOSS_FIRST ? 48 : 80, r, c, keep;
    uint8_t *to;

    if (!n) {
        box_fill(x, 40, w, h, PIC_TRANSPARENT);
        return 0;
    }
    for (r = 0; r != h; ++r) {
        keep = orig8(O_FADE + (n << 3) + (r & 7));
        to = pixel_at(x, 40 + r);
        for (c = w; c; --c, ++to) {
            if (!(keep & 0x80))
                *to = PIC_TRANSPARENT;
            keep = keep << 1 | keep >> 7;
        }
    }
    return 0;
}
