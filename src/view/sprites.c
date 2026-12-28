/* The things that move, on hardware sprites of 4 bits a pixel.
 *
 * At the start each picture is cut in tiles of 16 x 16, in pages of their own.
 * Pattern memory is a cache of the tiles: 128 of them, twice what a picture of
 * the game needs. A tile that is not there goes in a place that neither this
 * picture nor the one before uses, so it can be written at any time.
 */
#include <stdint.h>
#include <arch/zxn.h>

#include "sprite/sprite.h"
#include "view/view.h"

#define PATTERNS 128
#define NONE     0xFF

typedef struct { uint8_t tile, columns, rows, colours; } shape_t;

/* The shapes: 10 bats, then the pills and the rest, then the aliens. */
enum { S_BAT, S_PILL = 10, S_BALL = 23, S_MEGA, S_LASER, S_MOVER, S_SOLID, S_ALIEN, SHAPES = S_ALIEN + 35 };
BANK_ARRAY(shape_t, shapes, SHAPES);

static const uint16_t pics_room[SHAPES] = {
    PIC_BAT_W0, PIC_BAT_W1, PIC_BAT_W2, PIC_BAT_W3, PIC_BAT_W4, PIC_BAT_LASER, PIC_BAT_IN1, PIC_BAT_IN2, PIC_BAT_IN3, PIC_BAT_IN4,
    PIC_PILL_TWIN, PIC_PILL_GHOST, PIC_PILL_CATCH, PIC_PILL_LASER, PIC_PILL_DISRUPT, PIC_PILL_FIVE, PIC_PILL_SLOW, PIC_PILL_GROW,
    PIC_PILL_EXIT, PIC_PILL_SHRINK, PIC_PILL_SCROLL, PIC_PILL_LIFE, PIC_PILL_MYSTERY,
    PIC_BALL_NORMAL, PIC_BALL_MEGA, PIC_SHOT_LASER, PIC_MOVER_ON, PIC_MOVER_SOLID,
    PIC_ALIEN_A00, PIC_ALIEN_A01, PIC_ALIEN_A02, PIC_ALIEN_A03, PIC_ALIEN_A04, PIC_ALIEN_A05, PIC_ALIEN_A06, PIC_ALIEN_A07, PIC_ALIEN_A08,
    PIC_ALIEN_A09, PIC_ALIEN_A10, PIC_ALIEN_A11, PIC_ALIEN_A12, PIC_ALIEN_A13, PIC_ALIEN_A14, PIC_ALIEN_A15, PIC_ALIEN_A16, PIC_ALIEN_A17,
    PIC_ALIEN_A18, PIC_ALIEN_A19, PIC_ALIEN_A20, PIC_ALIEN_A21, PIC_ALIEN_A22, PIC_ALIEN_A23, PIC_ALIEN_A24, PIC_ALIEN_A25, PIC_ALIEN_A26,
    PIC_ALIEN_A27, PIC_ALIEN_A28, PIC_ALIEN_A29, PIC_ALIEN_A30, PIC_ALIEN_A31, PIC_ALIEN_A32, PIC_ALIEN_A33, PIC_ALIEN_A34
};
BANK_TABLE(uint16_t, pics);

/* The picture of each frame of the original's table, 38 of them. */
#define O_FRAMES     0x9E6D
#define O_COPIES     0xB14C             /* 4 of 114 bytes for each picture */
#define FRAMES       38
BANK_ARRAY(uint8_t, frame_pic, FRAMES);

BANK_ARRAY(uint8_t, place, TILES_MAX);  /* of a tile in pattern memory */
BANK_ARRAY(uint8_t, empty, TILES_MAX);  /* wholly transparent */
BANK_ARRAY(uint8_t, tile_at, PATTERNS);
BANK_ARRAY(uint8_t, used, PATTERNS);
static uint8_t now_n = 2, hand, tiles_n;

static void tile_cut(const pic_t *pic, shape_t *s, uint8_t tx, uint8_t ty)
{
    uint8_t *to = SP_PTR(WIN_TO) + ((uint16_t)(tiles_n & 63) << 7);
    const uint8_t *from;
    uint8_t r, c, y = ty, x, v, two = 0, any = 0;

    ZXN_WRITE_MMU2(PAGE_TILES + (tiles_n >> 6));
    ZXN_WRITE_MMU3(pic->page);
    for (r = 16; r; --r, ++y) {
        from = SP_PTR(WIN_FROM) + pic->off + y * pic->w + tx;
        x = tx;
        for (c = 0; c != 16; ++c, ++x) {
            v = y < (uint8_t)pic->h && x < (uint8_t)pic->w ? *from++ : PIC_TRANSPARENT;
            if (v != PIC_TRANSPARENT) {
                any = 1;
                s->colours = v & 0xF0;
            }
            two = two << 4 | (v & 15);
            if (c & 1)
                *to++ = two;
        }
    }
    empty[tiles_n++] = !any;
}

void sprites_start(void)
{
    uint8_t n, x, y;
    uint16_t p;
    pic_t pic;
    shape_t *s = shapes;

    for (n = 0; n != SHAPES; ++n, ++s) {
        pic_get(pics[n], &pic);
        s->tile = tiles_n;
        s->columns = (uint8_t)(pic.w + 15) >> 4;
        s->rows = (uint8_t)(pic.h + 15) >> 4;
        for (y = 0; y != s->rows; ++y)
            for (x = 0; x != s->columns; ++x)
                tile_cut(&pic, s, x << 4, y << 4);
    }
    for (n = 0; n != FRAMES; ++n) {
        p = O_FRAMES + (n << 3);
        p = (orig8(p) | (uint16_t)orig8(p + 1) << 8) - O_COPIES;
        for (x = 0; p; p -= 456)
            ++x;
        frame_pic[n] = S_ALIEN + x;
    }
    n = 0;
    do
        place[n] = NONE;
    while (++n);
    for (n = 0; n != PATTERNS; ++n)
        tile_at[n] = NONE;
}

/* Puts a tile in pattern memory, and returns its place. */
static uint8_t pattern_load(uint8_t tile)
{
    uint8_t p;

    do
        hand = (hand + 1) & (PATTERNS - 1);
    while (used[hand] == now_n || used[hand] == (uint8_t)(now_n - 1));
    p = hand;
    if (tile_at[p] != NONE)
        place[tile_at[p]] = NONE;
    tile_at[p] = tile;
    place[tile] = p;
    ZXN_WRITE_MMU3(PAGE_TILES + (tile >> 6));
    /* The interrupt selects a sprite, and that moves the place to write. */
    while (sprites_ready)
        ;
    sp_spr_4bpp_pattern_upload(p, 1, SP_PTR(WIN_FROM) + ((uint16_t)(tile & 63) << 7));
    return p;
}

/* ---- where the things are ---- */

/* Each has its place at the last two passes. A ball has one between them. */
typedef struct { uint8_t shape, x, y, was_x, was_y, moved; } spot_t;
enum { P_BAT, P_PILL = P_BAT + 4, P_BALL = P_PILL + PILLS, P_ALIEN = P_BALL + BALLS, P_SHOT = P_ALIEN + ALIENS, P_MOVER = P_SHOT + SHOTS, SPOTS = P_MOVER + MOVERS };
#define NOTHING 0xFF
BANK_ARRAY(spot_t, spots, SPOTS);
BANK_ARRAY(uint8_t, mid_x, BALLS);
BANK_ARRAY(uint8_t, mid_y, BALLS);

static uint8_t near(uint8_t a, uint8_t b, uint8_t limit) { return (uint8_t)(a - b + limit) <= (uint8_t)(limit << 1); }

/* The same thing went from the last place to x, y, unless it jumped. */
static void spot_set(spot_t *s, uint8_t shape, uint8_t x, uint8_t y)
{
    if (shape == NOTHING) {
        s->shape = NOTHING;
        return;
    }
    s->moved = 0;
    if (s->shape != NOTHING) {
        s->was_x = s->x;
        s->was_y = s->y;
        s->moved = near(x, s->was_x, 40) && near(y, s->was_y, 24);
    }
    s->shape = shape;
    s->x = x;
    s->y = y;
}

void sprites_new(void)
{
    uint8_t n;

    for (n = 0; n != SPOTS; ++n)
        spots[n].shape = NOTHING;
}

#define BAT_Y 176

void sprites_pass(void)
{
    spot_t *s = spots;
    uint8_t n, v, part;
    const ball_t *b = balls;
    const alien_t *a = aliens;

    spot_set(s++, bat_pic, bat_x, BAT_Y);
    if (bat_has & BAT_TWIN) {
        spot_set(s++, bat_pic, bat_x + bat_gap, BAT_Y);
        s->shape = (s + 1)->shape = NOTHING;
        s += 2;
    } else if (bat_has & BAT_GHOST) {
        v = (uint8_t)((int8_t)(bat_x - ghost_x) >> 1);
        for (n = part = 0; n != 3; ++n) {
            part += v;
            spot_set(s++, bat_pic, ghost_x + (uint8_t)((int8_t)part >> 1), BAT_Y);
        }
    } else {
        for (n = 3; n; --n, ++s)
            s->shape = NOTHING;
    }
    for (n = 0; n != PILLS; ++n)
        spot_set(s++, pills[n].type ? S_PILL - 1 + (pills[n].type >> 4) : NOTHING, pills[n].x, pills[n].y);
    v = game_has & GAME_MEGA ? S_MEGA : S_BALL;
    for (n = 0; n != BALLS; ++n, ++b) {
        spot_set(s++, b->flags & BALL_THERE ? v : NOTHING, b->x, b->y);
        mid_x[n] = half_x[n];
        mid_y[n] = half_y[n];
    }
    for (n = 0; n != ALIENS; ++n, ++a) {
        v = NOTHING;
        if (n < aliens_n && a->flags) {
            v = (uint8_t)(a->frame + a->first) >> 2;
            v = v < FRAMES ? frame_pic[v] : NOTHING;
        }
        spot_set(s++, v, a->x, a->y);
    }
    for (n = 0; n != SHOTS; ++n)
        spot_set(s++, shots[n].flags ? S_LASER : NOTHING, shots[n].x, shots[n].y);
    for (n = 0; n != MOVERS; ++n)
        spot_set(s++, n < movers_n && movers[n].flags & MOVER_THERE ? (movers[n].flags & MOVER_BREAKS ? S_MOVER : S_SOLID) : NOTHING, movers[n].x, movers[n].y);
}

static uint8_t between(uint8_t a, uint8_t b, uint8_t part)
{
    uint8_t d;

    if (part == 128)                    /* at 50 Hz it is this or the end */
        return a + (uint8_t)((int8_t)(b - a) >> 1);
    if (b >= a) {
        d = b - a;
        return a + (uint8_t)(((uint16_t)d * part + 128) >> 8);
    }
    d = a - b;
    return a - (uint8_t)(((uint16_t)d * part + 128) >> 8);
}

void sprites_make(uint16_t part)
{
    const spot_t *s = spots;
    const shape_t *f;
    uint8_t *to = sprite_bytes;
    uint8_t n, c, r, tile, y, x, p, count = 0, half = (uint8_t)part;
    uint16_t tx, sx;
    static uint8_t last;

    while (sprites_ready)
        ;
    ++now_n;
    for (n = 0; n != SPOTS; ++n, ++s) {
        if (s->shape == NOTHING)
            continue;
        x = s->x;
        y = s->y;
        if (s->moved && part < 256) {
            if (n >= P_BALL && n < P_BALL + BALLS) {
                c = n - P_BALL;
                if (part == 128) {
                    x = mid_x[c];
                    y = mid_y[c];
                } else if (part < 128) {
                    x = between(s->was_x, mid_x[c], half << 1);
                    y = between(s->was_y, mid_y[c], half << 1);
                } else {
                    x = between(mid_x[c], x, half << 1);
                    y = between(mid_y[c], y, half << 1);
                }
            } else {
                x = between(s->was_x, x, half);
                y = between(s->was_y, y, half);
            }
        }
        f = &shapes[s->shape];
        tile = f->tile;
        sx = (uint16_t)x + 32;
        y += 32;                        /* above the screen this goes round to 0 and up */
        for (r = f->rows; r; --r, y += 16) {
            tx = sx;
            for (c = f->columns; c; --c, ++tile, tx += 16)
                if (!empty[tile] && count != SPRITES_MAX) {
                    p = place[tile];
                    if (p == NONE)
                        p = pattern_load(tile);
                    used[p] = now_n;
                    *to++ = (uint8_t)tx;
                    *to++ = y;
                    *to++ = f->colours | (uint8_t)(tx >> 8);
                    *to++ = 0xC0 | (p >> 1);
                    *to++ = p & 1 ? 0xC0 : 0x80;
                    ++count;
                }
        }
    }
    r = count;
    while (count < last) {
        *to++ = 0;
        *to++ = 0;
        *to++ = 0;
        *to++ = 0x40;
        *to++ = 0;
        ++count;
    }
    last = r;
    sprite_n = count;
    sprites_ready = 1;
}
