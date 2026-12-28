/* What happens in the game. See rules.h. */
#include "rules/rules.h"

/* Addresses of the original's tables. */
#define O_KINDS     0x5B80
#define O_LAYOUTS   0x5B90
#define O_SIZES     0x8B41          /* the bat's pictures while it changes size */
#define O_MYSTERY   0x8201
#define O_ANGLES    0x9B34
#define O_COLOURS   0x9CF7
#define O_POINTS    0x9D07
#define O_WAYS      0xA0C0
#define O_WIDTHS    0xA99A
#define O_GROUNDS   0xF3F4

#define FREE(c)     ((c) == dark || (c) == light)
#define FRAME_COLOUR 0x47

/* ---- points ---- */

static uint8_t two_digits(uint8_t a, uint8_t b, uint8_t *carry)
{
    uint8_t low = (a & 15) + (b & 15) + *carry, high = (a >> 4) + (b >> 4);

    if (low > 9) {
        low -= 10;
        ++high;
    }
    *carry = high > 9;
    if (*carry)
        high -= 10;
    return high << 4 | low;
}

void points(uint8_t high, uint8_t low)
{
    uint8_t carry = 0, was = score[0];

    score[2] = two_digits(score[2], low, &carry);
    score[1] = two_digits(score[1], high, &carry);
    score[0] = two_digits(was, 0, &carry);
    if (score[0] == 5 && was == 4) {
        effect(5);
        ++lives;
    }
}

/* ---- rounds ---- */

static uint8_t packed(void)
{
    uint8_t v;

    while (!next_left)
        next_left = orig8(next_at++);
    v = orig8(next_at);
    if (next_left < 0x42) {
        --next_left;
        ++next_at;
    } else if (!++next_left)
        ++next_at;
    return v;
}

static void layout_read(void)
{
    uint8_t row, n, v;

    aliens_n = packed();
    if (aliens_n >= 5)
        --aliens_n;
    aliens_kind = packed();
    for (row = 0; row != BRICKS; row += COLUMNS)
        for (n = COLUMNS; n;) {
            v = packed();
            bricks[row + --n] = v;
        }
}

/* The cell of the right half of brick n. */
static uint16_t brick_cell(uint8_t n)
{
    uint8_t row = 1;

    for (; n >= COLUMNS; n -= COLUMNS)
        ++row;
    return ((uint16_t)row << 5) + 30 - (n << 1);
}

/* The two cells of a hard brick shine. c is the right one. */
static void shine(uint16_t c)
{
    uint8_t v = cells[c] | 0x38;

    cells[c--] = v;
    cells[c] = v;
    if (shines_n != SHINES)
        shines[shines_n++] = c;
}

static void round_start(void)
{
    uint8_t n, v, k = 0, side = bat_x, had, kind;
    uint16_t c, p;
    mover_t *m = movers;

    round_shown = two_digits(round_shown, 1, &k);
    ++round_;
    boss = round_ == 34 ? BOSS_DOH : round_ == 17 ? BOSS_FIRST : 0;
    p = O_GROUNDS + 32 + (boss ? 4 : round_ & 3) * 34;
    dark = orig8(p);
    light = orig8(p + 1);
    shines_n = backs_n = 0;

    layout_read();
    if (side < 0x10)                    /* out at the right: the second layout */
        layout_read();
    else {
        /* Over the other one, to get to the next round */
        had = aliens_n;
        kind = aliens_kind;
        for (n = (uint8_t)(BRICKS + 2); n; --n)
            packed();
        aliens_n = had;
        aliens_kind = kind;
    }

    for (c = 0; c != CELLS; ++c) {
        k = (uint8_t)c & 31;
        cells[c] = c < 32 || k == 31 || k <= 8 ? 7 : light;
    }
    hits_left = 0;
    for (n = 0; n != BRICKS; ++n) {
        k = bricks[n] & 15;
        looks[n] = 0;
        if (!k)
            continue;
        if (k < 14 && k != 12)
            ++hits_left;
        if (k >= 12)
            bricks[n] |= (uint8_t)((round_ << 1 & 0xF0) + 16);
        v = k == 11 || k == 15 ? light : orig8(O_COLOURS + k);
        looks[n] = k == 13 || k == 14 ? 2 : 1;
        c = brick_cell(n);
        cells[c] = cells[c - 1] = v;
        if (v == 0x56 || v == 7)
            shine(c);
    }
    /* The shadows, down and right of what is there. */
    for (c = 8; c != CELLS - 32; ++c) {
        k = (uint8_t)c & 31;
        if (k >= 8 && k != 31 && cells[c + 33] == light && !FREE(cells[c]))
            cells[c + 33] = dark;
    }
    for (n = 0; n != BRICKS; ++n) {
        k = bricks[n] & 15;
        if (k != 11 && k != 15)
            continue;
        m->flags = k == 15 ? 0xF4 : 0xF9;
        bricks[n] = looks[n] = 0;
        c = brick_cell(n);
        if (cells[c] == dark)
            cells[c] = cells[c - 1] = light;
        m->x = (uint8_t)(((uint8_t)c & 31) - 1) << 3;
        m->y = (uint8_t)(c >> 5) << 3;
        ++m;
    }
    movers_n = (uint8_t)(m - movers);
}

/* What the original has in memory when it starts. A game does not set these. */
void rules_start(void)
{
    uint8_t n;

    balls[0].xf = orig8(0xA002);
    balls[0].yf = orig8(0xA004);
    combo = orig8(0x9E54);
    bat_w = orig8(0x9E57);
    ghost_x = orig8(0x9E59);
    fire_wait = orig8(0x9E5B);
    spread = orig8(0x9E5C);
    exit_light = orig8(0x9E60);
    door_x = orig8(0x9E68);
    boss_colour = orig8(0x8471);
    fire_rate = orig8(0x8E14);
    mouth_wait = 4;
    for (n = 0; n != 32; ++n)
        ball_steps[n] = orig8(O_ANGLES + (n << 1)) | (uint16_t)orig8(O_ANGLES + 1 + (n << 1)) << 8;
}

static uint16_t last_at;
static uint8_t last_left, last_side;

void round_next(void)
{
    last_at = next_at;
    last_left = next_left;
    last_side = bat_x;
    round_start();
}

void game_new(uint8_t again)
{
    uint8_t k = 0;

    if (again) {
        next_at = last_at;
        next_left = last_left;
        bat_x = last_side;
        --round_;
        round_shown = two_digits(round_shown, 0x99, &k);
    } else {
        next_at = O_LAYOUTS;
        next_left = 0;
        bat_x = 0;
        round_ = round_shown = 0;
    }
    lives = 4;
    score[0] = score[1] = score[2] = 0;
    round_next();
}

static void colour_box(uint16_t c, uint8_t w, uint8_t h, uint8_t colour)
{
    uint8_t n;

    for (; h; --h, c += 32 - w)
        for (n = w; n; --n)
            cells[c++] = colour;
}

/* ---- the bat ---- */

void bat_set(uint8_t n)
{
    uint8_t w = orig8(O_WIDTHS + n);

    bat_x += (int8_t)(uint8_t)(bat_w - w) >> 1;
    bat_w = w;
    bat_pic = n;
}

void bat_new(void)
{
    uint8_t n;
    uint16_t c;
    static const alien_t none;

    /* The doors, and 3 of 5 pieces of the sides, have the frame's colour. */
    for (n = 12; n != 28; ++n)
        if (n < 16 || n >= 24)
            cells[n] = FRAME_COLOUR;
    for (n = 0, c = 32 + 8; c < CELLS; c += 32) {
        if (n < 3)
            cells[c] = cells[c + 23] = FRAME_COLOUR;
        if (++n == 5)
            n = 0;
    }
    if (boss) {
        hits_left = ((boss ^ 2) << 3) + 8;
        aliens_n = 4;
    }
    for (n = 0; n != 6; ++n)
        aliens[n] = none;
    pills[0].type = pills[1].type = 0;
    door = bat_dx = bat_gap = mouth = 0;
    timer = 0x300;
    speed = 3;
    bat_x = 0x90;
    bat_has = game_has = 0;
    scrolls = 0;
    if (boss == BOSS_FIRST)
        colour_box(5 * 32 + 15, 10, 6, 0x43);
    else if (boss)
        colour_box(5 * 32 + 17, 6, 10, 2);
}

void bat_ready(void)
{
    uint8_t n;

    hold = 0x7F;
    for (n = 0; n != BALLS; ++n) {
        balls[n].flags = 0;
        if (n)
            balls[n].x = balls[n].xf = balls[n].y = balls[n].yf = balls[n].angle = 0;
    }
    balls[0].flags = 0x7F;
    balls[0].x = half_x[0] = 0x94;
    balls[0].y = half_y[0] = 0xAA;
    balls[0].angle = 0;
    for (n = 0; n != SHOTS; ++n)
        shots[n].flags = shots[n].x = shots[n].y = 0;
}

static void bat_twin(void)
{
    if (!(bat_has & BAT_TWIN))
        return;
    if (bat_has & BAT_OPENS && !(bat_has & BAT_CLOSES)) {
        bat_gap += 4;
        if (bat_gap >= 37) {
            bat_gap -= 4;
            bat_has &= (uint8_t)~(BAT_OPENS | BAT_CLOSES);
        }
    } else if (bat_has & (BAT_OPENS | BAT_CLOSES)) {
        bat_gap -= 4;
        if (!bat_gap)
            bat_has &= (uint8_t)~(BAT_OPENS | BAT_CLOSES | BAT_TWIN);
    }
}

/* The bat takes the pictures from orig8(at + 1) on, 3 passes each. */
static void resize(uint16_t at)
{
    resize_at = at;
    resize_wait = 1;
    game_has |= GAME_RESIZE;
}

static void resize_step(void)
{
    uint8_t n;

    if (--resize_wait)
        return;
    resize_wait = 3;
    n = orig8(++resize_at);
    if (n == 0xFF) {
        --resize_at;
        game_has &= (uint8_t)~GAME_RESIZE;
        return;
    }
    bat_set(n);
}

static void resize_to(uint16_t at)
{
    if (bat_w != orig8(at))
        resize(at + 1);
}

/* ---- bricks ---- */

/* A cell that goes from shadow to light, and the other way. `was` is a variable of its
 * own: for `if (*cell == dark) *cell = light;` zsdcc loads HL with the address of `dark`
 * and then stores through it. */
static void light_up(uint8_t *cell)
{
    uint8_t was = dark;

    if (*cell == was)
        *cell = light;
}

static void darken(uint8_t *cell)
{
    uint8_t was = light;

    if (*cell == was)
        *cell = dark;
}

/* One less to break. At the last one the balls go and the exits open. */
static void hit_count(void)
{
    uint8_t n;

    if (--hits_left)
        return;
    for (n = 0; n != BALLS; ++n)
        balls[n].flags = 0;
    game_has |= GAME_EXIT;
}

static void boss_hit(void)
{
    uint8_t was = boss;

    effect(2);
    if (--hits_left) {
        boss_colour = 0x48;
        return;
    }
    boss_fades = was;
    if (was == BOSS_DOH) {
        outcome = PASS_WON;
        return;
    }
    boss = 0;
    colour_box(5 * 32 + 15, 10, 10, 0x4D);
    game_has |= GAME_EXIT;
}

/* A ball or a shot hits the obstacle at cell c. */
static void brick_hit(uint16_t c)
{
    uint8_t n, v, k, stays;
    pill_t *pill;

    if (boss) {
        boss_hit();
        return;
    }
    c = (c + 1) & ~1;
    n = (uint8_t)((c >> 5) - 1) * COLUMNS + 15 - ((uint8_t)(c & 31) >> 1);
    if (n >= BRICKS)
        return;
    v = bricks[n];
    if (game_has & GAME_MEGA) {
        v &= 15;
        if (v != 12) {
            if (v == 14)
                ++hits_left;
            v = 1;
        }
        bricks[n] = v;
    }
    k = v & 15;
    if (k >= 12) {
        if (k != 14) {
            stays = v >= 16;
            v -= 16;
            bricks[n] = v;
        } else
            stays = 1;
        if (stays) {
            if (cells[c] == 0x56 || cells[c] == 7) {
                effect(7);
                shine(c);
            }
            return;
        }
    }
    if (v == 0xFC) {                    /* it comes back */
        if (backs_n != BACKS) {
            backs[backs_n].wait = 0x40;
            backs[backs_n].brick = n;
            backs[backs_n++].cell = c;
        }
    } else {
        hit_count();
        effect(2);
    }
    k = orig8(O_POINTS + k);
    points(k & 15, k & 0xF0);
    v &= 0xF0;
    if (v && v != 0xF0 && chance() & 3) {
        pill = &pills[pill_next];
        if (!pill->type) {
            pill->type = v;
            pill->x = (uint8_t)((c & 31) - 1) << 3;
            pill->y = (uint8_t)(c >> 5) << 3;
            pill_next ^= 1;
        }
    }
    looks[n] = 0;
    /* The ground is there again, in shadow or in light, and so is its own shadow gone. */
    cells[c] = FREE(cells[c - 33]) ? light : dark;
    cells[c - 1] = FREE(cells[c - 34]) ? light : dark;
    light_up(&cells[c + 32]);
    light_up(&cells[c + 33]);
}

void shine_step(void)
{
    const uint16_t *from = shines;
    uint16_t *to = shines, c;
    uint8_t n, v;

    for (n = shines_n; n; --n) {
        c = *from++;
        v = cells[c];
        if (v == 7 || v == 0x56 || FREE(v)) {
            --shines_n;
            continue;
        }
        v -= 8;
        cells[c] = cells[c + 1] = v;
        *to++ = c;
    }
}

static void back_step(void)
{
    const back_t *from = backs;
    back_t *to = backs;
    uint8_t n;
    uint16_t c;

    for (n = backs_n; n; --n, ++from) {
        if (from->wait != 1) {
            to->wait = from->wait - 1;
            to->brick = from->brick;
            to->cell = from->cell;
            ++to;
            continue;
        }
        bricks[from->brick] = 0x2C;
        looks[from->brick] = 1;
        c = from->cell;
        cells[c] = 7;
        shine(c);
        darken(&cells[c + 32]);
        darken(&cells[c + 33]);
        --backs_n;
    }
}

/* ---- bricks that move ---- */

static void movers_look(void)
{
    mover_t *m = movers;
    uint8_t n;
    uint16_t c;

    for (n = movers_n; n; --n, ++m) {
        if (!(m->flags & MOVER_THERE) || m->x & 7)
            continue;
        c = ((uint16_t)(m->y & 0xF8) << 2) + (m->x >> 3);
        c = m->flags & MOVER_RIGHT ? c + 2 : c - 1;
        if (!FREE(cells[c]))
            m->flags &= (uint8_t)~MOVER_GOES;
    }
}

static void movers_move(void)
{
    mover_t *m = movers;
    uint8_t n;

    for (n = movers_n; n; --n, ++m) {
        if (m->flags & MOVER_WAITS)
            continue;
        if (!(m->flags & MOVER_GOES))
            m->flags ^= MOVER_GOES | MOVER_RIGHT;
        else if (m->flags & MOVER_RIGHT)
            m->x += 2;
        else
            m->x -= 2;
    }
}

/* ---- aliens ---- */

/* Is something in the cells of an alien at x, y? */
static uint8_t alien_stops(alien_t *a, uint8_t x, uint8_t y)
{
    uint8_t columns = x & 6 ? 3 : 2, rows, n;
    uint16_t c;

    ++y;
    rows = (y & 7) < 2 ? 2 : 3;
    c = ((uint16_t)(y & 0xF8) << 2) + (x >> 3);
    a->at = c;
    for (; rows; --rows, c += 32 - columns) {
        if (c >= CELLS)
            break;
        for (n = columns; n; --n, ++c)
            if (!FREE(cells[c]))
                return 1;
    }
    return 0;
}

static void alien_hit(alien_t *a)
{
    points(1, 0);
    if (a->flags & ALIEN_WALKS) {
        a->flags &= 0x7D;
        a->frame = 0xFF;
        a->frames = 0x32;
        a->first = 0x68;
        effect(10);
    } else if (a->way < 128)
        a->way = -a->way;
}

static void alien_new(alien_t *a)
{
    uint8_t kind = aliens_kind;

    door = 6;
    a->y = 0xE6;
    door_x ^= 0xA0;
    a->x = door_x;
    a->flags = kind == 6 ? 0x82 : 0x86;
    if (kind > 6)
        kind = chance() & 3;
    kind <<= 1;
    a->first = orig8(O_KINDS + kind);
    a->frames = orig8(O_KINDS + 1 + kind);
}

static void alien_store(alien_t *a, uint8_t x, uint8_t y)
{
    a->x = x;
    a->y = y;
    ++a->beat;
    if (y >= 0xBC)
        a->flags = 0;
}

static void hopper(alien_t *a)
{
    uint8_t v = ++a->way, x = a->x, y, was;

    v += 16;
    if (v >= 32)
        v = (uint8_t)(v - 32) & 0x80 ? 0 : 32;
    y = a->y + (uint8_t)((int8_t)(v - 16) >> 1);
    if (y >= 0xBF) {
        a->flags = 0;
        return;
    }
    if (alien_stops(a, x, y)) {
        v = a->way & 0x80 ? 0 : a->way;
        a->way = 1 - v;
        return;
    }
    if (!(timer & 1)) {
        was = x;
        if (a->flags & ALIEN_LEFT) {
            --x;
            v = was & 7;
        } else {
            ++x;
            v = (was & 7) - 1;
        }
        if (!v && alien_stops(a, x, y)) {
            a->flags ^= ALIEN_LEFT;
            x = was;
        }
    }
    alien_store(a, x, y);
}

static void walker(alien_t *a)
{
    uint8_t tries, r, x, y;
    uint16_t c;

    if ((a->x & 0x0E) == 8 && a->beat >= 15 && a->way != 4) {
        c = a->at + 64;
        if (c < CELLS - 2 && FREE(cells[c]) && !FREE(cells[c + 2]))
            a->way = a->beat = 0;
    }
    for (tries = 5; tries; --tries) {
        if (a->beat >= 14 && a->y >= 0x48) {
            r = chance() & 3;
            a->way = (a->way + (r >> 1) - (r & 1)) & 7;
            a->beat = 0;
        }
        x = a->x + orig8(O_WAYS + a->way * 2);
        y = a->y + orig8(O_WAYS + 1 + a->way * 2);
        if (!alien_stops(a, x, y))
            break;
        a->way = (a->way + (uint8_t)((uint8_t)timer & 4) - 2) & 6;
        a->beat = 0;
    }
    if (!tries)
        a->way = 0;
    alien_store(a, x, y);
}

static void aliens_move(void)
{
    alien_t *a = aliens;
    uint8_t n;
    uint16_t x;

    for (n = aliens_n; n; --n, ++a) {
        if (boss == BOSS_DOH) {
            if (!a->flags)
                continue;
            x = ((uint16_t)a->x << 8 | a->way) + a->at;
            a->x = (uint8_t)(x >> 8);
            a->way = (uint8_t)x;
            a->y += 3;
            if (a->y >= 0xBC)
                a->flags = 0;
        } else if (!a->flags) {
            if (!door)
                alien_new(a);
        } else if (!(a->flags & ALIEN_IN)) {
            if ((uint8_t)(++a->y + 0x1E) >= 0x26) {
                door = 0x8F;
                a->flags |= ALIEN_IN;
                a->way = 0;
            }
        } else if (!(a->flags & ALIEN_WHOLE)) {
            if (a->frame++ >= 0x28) {
                a->flags = 0;
                if (a->y < 8)
                    door = 0x8F;
            }
        } else if (a->flags & ALIEN_WALKS)
            walker(a);
        else
            hopper(a);
    }
}

static void aliens_turn(void)       /* their pictures */
{
    alien_t *a = aliens;
    uint8_t n;

    for (n = aliens_n; n; --n, ++a)
        if (a->flags && ++a->frame >= a->frames)
            a->frame = 0;
}

static void door_step(void)
{
    uint8_t state = door & 0x7F, n, c;

    if (timer & 1)
        return;
    c = (door_x >> 3) - 1;
    door_pic = state;
    door_pic_x = door_x;
    for (n = 0; n != 4; ++n)
        cells[c + n] = FRAME_COLOUR;
    if (door & 0x80) {
        state -= 3;
        door = state ? state | 0x80 : 0;
    } else if (state != 15)
        door = state + 3;
    else
        cells[c + 1] = cells[c + 2] = dark;
}

/* ---- shots and the last boss ---- */

static void shot_move(shot_t *s)
{
    uint8_t low = s->x - 12, high = low + 26, n;
    mover_t *m = movers;
    alien_t *a = aliens;
    uint16_t c;

    s->y -= 8;
    if (!s->y)
        goto gone;
    for (n = movers_n; n; --n, ++m)
        if (m->flags && m->x >= low && m->x < high && m->y == s->y) {
            if (m->flags & MOVER_BREAKS) {
                hit_count();
                m->flags = 0;
            }
            goto gone;
        }
    for (n = aliens_n; n; --n, ++a)
        if (a->flags & 0x80 && a->y >= (uint8_t)(s->y - 8) && a->y < s->y && a->x >= low && a->x < high) {
            a->way = 4;
            alien_hit(a);
            goto gone;
        }
    c = ((uint16_t)(s->y & 0xF8) << 2) + (s->x >> 3);
    for (n = 3; n; --n, ++c)
        if (!FREE(cells[c])) {
            brick_hit(c);
            goto gone;
        }
    return;
gone:
    s->flags = 0;
}

static void doh_step(void)
{
    alien_t *a = aliens;
    uint8_t n;

    mouth += 2;
    if (mouth < 0x40 || mouth >= 0x80)
        return;
    if (--mouth_wait)
        return;
    mouth_wait = 6;
    for (n = 3; n; --n, ++a)
        if (!a->flags) {
            a->flags = 0xFF;
            a->x = 0x98;
            a->y = 0x58;
            a->at = (uint16_t)(int16_t)(int8_t)(uint8_t)(bat_x - 0x90) * 8;
            a->first = 0x94;
            a->frames = 2;
            return;
        }
}

static void shots_move(void)
{
    uint8_t n;

    for (n = 0; n != SHOTS && !outcome; ++n)
        if (shots[n].flags)
            shot_move(&shots[n]);
    if (boss == BOSS_DOH && !outcome)
        doh_step();
}

/* Returns 1 when all places are taken. */
static uint8_t shot_new(void)
{
    uint8_t n;

    if (--fire_wait)
        return 0;
    fire_wait = 1;
    if (fire_rate != 2 && !(keys & KEY_FIRE))
        return 0;
    fire_wait = fire_rate;
    effect(8);
    for (n = 0; n != SHOTS; ++n)
        if (!shots[n].flags) {
            shots[n].flags = 0xFF;
            shots[n].x = (bat_x + 8) & 0xFE;
            shots[n].y = 0xB0;
            return 0;
        }
    return 1;
}

/* ---- pills ---- */

static ball_t *ball_there(void)
{
    uint8_t n;

    for (n = 0; n != BALLS; ++n)
        if (balls[n].flags & BALL_THERE)
            return &balls[n];
    return 0;
}

static void ball_copy(ball_t *to, const ball_t *from)
{
    to->flags = from->flags;
    to->x = from->x;
    to->xf = from->xf;
    to->y = from->y;
    to->yf = from->yf;
}

static void more_balls(uint8_t count)
{
    ball_t *b = ball_there(), from;
    uint8_t n, angle;

    if (!b)
        return;
    from = *b;
    from.flags = 0xFF;
    b->flags = 0;
    angle = from.angle + (count >> 1);
    for (n = 0, b = balls; n != BALLS; ++n, ++b) {
        if (b->flags & BALL_THERE)
            continue;
        ball_copy(b, &from);
        angle = (angle - 1) & 15;
        b->angle = angle;
        if (!--count)
            return;
    }
}

static void all_balls(void)
{
    ball_t *from = balls, *b;
    uint8_t n;

    for (n = 6; from->flags < 0xC0; ++from)
        if (!--n)
            return;
    for (n = BALLS, b = balls; n; --n, ++b)
        if (b->flags < 0xC0) {
            ball_copy(b, from);
            b->angle = n - 1;
        }
}

static void stream(void)
{
    ball_t *b = ball_there();

    if (!b)
        return;
    seed_x = b->x;
    b->xf = 0x80;
    seed_y = b->y;
    b->yf = 0x80;
    seed_angle = b->angle;
    seed_at = (uint8_t)(b - balls) + 1;
    game_has |= GAME_STREAM;
}

static void stream_step(void)
{
    ball_t *b;

    while (seed_at < BALLS && balls[seed_at].flags & BALL_THERE)
        ++seed_at;
    if (seed_at >= BALLS) {
        game_has &= (uint8_t)~(GAME_STREAM | 4);
        return;
    }
    b = &balls[seed_at];
    b->flags = 0xFF;
    b->x = seed_x;
    b->xf = 0x80;
    b->y = seed_y;
    b->yf = 0x80;
    seed_angle = (seed_angle + 1) & 15;
    b->angle = seed_angle;
    ++seed_at;
}

static void laser(uint8_t rate)
{
    fire_rate = rate;
    bat_has |= BAT_LASER;
    game_has &= (uint8_t)~GAME_RESIZE;
    bat_set(5);
}

static void pill_take(uint8_t kind)
{
    uint8_t v;
    uint16_t p;

    switch (kind) {
    case 1:
        bat_has = (bat_has & (uint8_t)~BAT_CLOSES) | BAT_TWIN | BAT_OPENS;
        break;
    case 2:
        bat_has |= BAT_GHOST;
        ghost_x = bat_x;
        break;
    case 3:
        bat_has |= BAT_CATCH;
        break;
    case 4:
        laser(8);
        break;
    case 5:
        bat_has |= BAT_DISRUPT;
        more_balls(3);
        break;
    case 6:
        more_balls(5);
        break;
    case 7:
        speed = (speed >> 1) + 1;
        break;
    case 8:
        effect(6);
        resize_to(O_SIZES + 6);
        break;
    case 9:
        game_has |= GAME_EXIT;
        break;
    case 10:
        effect(14);
        resize_to(O_SIZES);
        break;
    case 11:
        bat_has |= BAT_SCROLL;
        break;
    case 12:
        effect(5);
        ++lives;
        break;
    case 13:
        for (p = O_MYSTERY + (uint8_t)timer; (v = orig8(p) & 7) >= 6; ++p)
            ;
        if (v == 1 || v == 4)
            game_has |= GAME_MEGA;
        if (v == 2)
            laser(2);
        else if (v == 3)
            stream();
        else if (v == 5) {
            stream();
            game_has |= 4;
        }
        else if (v != 1)
            all_balls();
        break;
    }
}

static void pill_move(pill_t *p)
{
    uint8_t x, kind;

    p->y += 2;
    if (p->y == 192) {
        p->type = 0;
        return;
    }
    if (p->y != 176)
        return;
    x = p->x + 12;
    if (x < bat_x || (uint8_t)(bat_x + bat_w + bat_gap - 4) < p->x)
        return;
    points(16, 0);
    kind = p->type >> 4;
    p->type = 0;
    bat_has &= BAT_TWIN | BAT_LASER;
    if (bat_has & BAT_TWIN)
        bat_has |= BAT_CLOSES;
    if (bat_has & BAT_LASER) {
        bat_has &= BAT_TWIN | BAT_CLOSES;
        bat_set(3);
    }
    game_has &= (uint8_t)~GAME_MEGA;
    if (bat_w > 32)
        resize(O_SIZES + 12);
    else if (bat_w < 32)
        resize(O_SIZES + 17);
    pill_take(kind);
}

/* ---- balls ---- */

static uint8_t minus(uint8_t v) { return -v; }

/* Where on the bat is a ball that is `at` pixels from its left end? */
static uint8_t bat_angle(uint8_t at)
{
    uint8_t part = (bat_w >> 3) + 1, a, was, angle;
    uint8_t half = bat_w >> 1;

    a = at - 1;
    if (a < half) {
        a -= half;
        angle = 0xFF;
        do {
            ++angle;
            was = a;
            a += part;
        } while (a >= was);
    } else {
        a -= half;
        angle = 16;
        do {
            --angle;
            was = a;
            a -= part;
        } while (was >= part);
    }
    return angle;
}

/* The ball is at the height of the bat. 1: the bat has it, 2: a ghost. */
static uint8_t bat_meets(ball_t *b, uint8_t x)
{
    uint8_t at, left;

    if (bat_has & BAT_TWIN) {
        left = bat_x + bat_gap - 5;
        if (left < x) {
            at = x - left;
            if (bat_w >= at)
                goto yes;
        }
    }
    left = bat_x - 5;
    if (left < x) {
        at = x - left;
        if (bat_w >= at)
            goto yes;
    }
    if (!(bat_has & BAT_GHOST))
        return 0;
    if (bat_x >= ghost_x)
        at = bat_x >= x && ghost_x < x;
    else
        at = (uint8_t)(bat_x + 31) < x && (uint8_t)(ghost_x + 31) >= x;
    if (!at)
        return 0;
    effect(9);
    return 2;
yes:
    b->angle = bat_angle(at);
    combo = 0;
    effect(1);
    if (bat_has & BAT_CATCH) {
        hold = 0x40;
        b->flags &= 0x7F;
    }
    return 1;
}

/* A ball went down onto bricks. After many times, all go faster and turn. */
static void combo_step(void)
{
    uint8_t n;

    if (--combo)
        return;
    if (speed < 6)
        ++speed;
    for (n = 0; n != BALLS; ++n)
        balls[n].angle = (balls[n].angle + 1) & 15;
    combo = 20;
}

/* The way of a ball in a pass. */
enum { FLY_ON, FLY_GONE, FLY_LAST };
static uint16_t x, y, dx, dy;           /* static, because that is faster than on the stack */
static uint8_t ball_fly(ball_t *b, uint8_t n)
{
    uint16_t c;
    uint8_t at_x, at_y, steps, h, r, half, was;

    x = (uint16_t)b->x << 8 | b->xf;
    y = (uint16_t)b->y << 8 | b->yf;
    r = b->angle << 1;
    dy = ball_steps[r];
    dx = ball_steps[r + 1];
    at_y = dy & 0x8000 ? 5 : 6;
    at_x = dx & 0x8000 ? 5 : 6;
    half = speed - (speed >> 1);
    for (steps = speed; steps; --steps) {
        if (steps == half) {
            half_x[n] = (uint8_t)(x >> 8);
            half_y[n] = (uint8_t)(y >> 8);
        }
        was = (uint8_t)(y >> 8);
        y += dy;
        h = (uint8_t)(y >> 8);
        if (h != was) {
            if (h == 0xAD) {
                r = bat_meets(b, (uint8_t)(x >> 8));
                if (r != 2) {
                    if (r)
                        y = (y & 0xFF) | 0xAA00;
                    break;
                }
                goto turn_y;
            }
            if (h == 0xBC) {
                b->y = 0xF6;
                b->flags = bat_has & BAT_DISRUPT && n < 3 ? 0xBF : 0;
                return ball_there() ? FLY_GONE : FLY_LAST;
            }
            if (h == 7)
                goto turn_y;
            if ((h & 7) != at_y || h >= 0x90)
                goto go_x;
            c = ((uint16_t)((h + 2) & 0xF8) << 2) + ((uint8_t)((uint8_t)(x >> 8) + 2) >> 3);
            if (FREE(cells[c]))
                goto go_x;
            if (!(dy & 0x8000))
                combo_step();
            brick_hit(c);
            if (outcome)
                return FLY_ON;
            if (game_has & GAME_MEGA)
                goto go_x;
            if (!(dy & 0x8000))
                y = (y & 0xFF) | (uint16_t)(uint8_t)(((h + 2) & 0xF8) - 5) << 8;
turn_y:
            at_y ^= 3;
            dy = -dy;
            b->angle ^= 7;
            y += dy;
        }
go_x:
        was = (uint8_t)(x >> 8);
        x += dx;
        h = (uint8_t)(x >> 8);
        if (h != was) {
            if (h == 0x47 || h == 0xF2)
                goto turn_x;
            if ((h & 7) != at_x || (uint8_t)(y >> 8) >= 0x90)
                continue;
            c = ((uint16_t)((uint8_t)((uint8_t)(y >> 8) + 2) & 0xF8) << 2) + ((uint8_t)(h + 2) >> 3);
            if (FREE(cells[c]))
                continue;
            brick_hit(c);
            if (outcome)
                return FLY_ON;
            if (game_has & GAME_MEGA)
                continue;
            if (!(dx & 0x8000))
                x = (x & 0xFF) | (uint16_t)(uint8_t)(((h + 2) & 0xF8) - 5) << 8;
turn_x:
            at_x ^= 3;
            dx = -dx;
            b->angle ^= 15;
            x += dx;
        }
    }
    b->x = (uint8_t)(x >> 8);
    b->xf = (uint8_t)x;
    b->y = (uint8_t)(y >> 8);
    b->yf = (uint8_t)y;
    return FLY_ON;
}

static uint8_t mover_meets(ball_t *b)
{
    mover_t *m = movers;
    uint8_t n, left = b->x - 15, right = b->x + 6, top = b->y - 6, bottom = b->y + 5, in_x, in_y, v;

    for (n = movers_n; n; --n, ++m) {
        if (!(m->flags & MOVER_THERE) || m->x >= right || m->x < left || m->y < top || m->y >= bottom)
            continue;
        if (m->flags & MOVER_BREAKS || game_has & GAME_MEGA) {
            if (!(m->flags & MOVER_BREAKS))
                ++hits_left;
            hit_count();
            m->flags = 0;
            effect(2);
        } else {
            m->flags &= (uint8_t)~MOVER_WAITS;
            effect(7);
        }
        points(1, 0);
        if (game_has & GAME_MEGA)
            return 1;
        in_x = b->angle & 8 ? right - m->x : m->x - left;
        in_y = (b->angle + 4) & 8 ? bottom - m->y : m->y - top;
        if (in_y < in_x) {
            b->angle ^= 7;
            b->y = (uint8_t)(b->angle - 4) < 8 ? m->y + 8 : m->y - 6;
        } else {
            b->angle ^= 15;
            v = b->angle < 8 ? m->x - 6 : m->x + 16;
            if (v < 0xF1 && v >= 0x48)
                b->x = v;
        }
        return 1;
    }
    return 0;
}

static void ball_aliens(ball_t *b)
{
    alien_t *a = aliens;
    uint8_t n, left = b->x - 15, right = b->x + 6, top = b->y - 6, bottom = b->y + 5;

    if (boss == BOSS_DOH)
        return;
    for (n = aliens_n; n; --n, ++a)
        if (a->flags & 0x80 && a->x < right && a->x >= left && a->y >= top && a->y < bottom) {
            alien_hit(a);
            n = b->angle;
            if (!(chance() & 1))
                n ^= 15;
            n ^= 8;
            b->angle = (n + (chance() >> 1 & 1)) & 15;
            return;
        }
}

static void balls_move(void)
{
    ball_t *b = balls, *from;
    uint8_t n, x;

    if (hold)
        --hold;
    for (n = 0; n != BALLS; ++n, ++b) {
        if (!b->flags)
            continue;
        half_x[n] = b->x;
        half_y[n] = b->y;
        if (!(b->flags & BALL_FREE)) {
            x = b->x - bat_dx;
            if (x < 0x48)
                x = 0x48;
            if (x >= 0xF0)
                x = 0xEF;
            b->x = x;
            if (!(keys & KEY_FIRE) && hold)
                continue;
            b->flags |= BALL_FREE;
        } else if (!(b->flags & BALL_THERE)) {
            if (++b->y)
                continue;
            from = ball_there();
            if (!from)
                continue;
            ball_copy(b, from);
            spread = minus(spread);
            b->angle = (from->angle + spread) & 15;
        }
        x = ball_fly(b, n);
        if (x == FLY_LAST)
            outcome = PASS_LOST;
        if (outcome)
            return;
        if (x == FLY_GONE)
            continue;
        if (!mover_meets(b))
            ball_aliens(b);
    }
}

/* ---- the bat moves ---- */

static void bat_move(void)
{
    uint8_t was = bat_x, x, v = bat_step, limit = speed + 2, edge;

    keys = keys_read();
    if (keys & KEY_RIGHT) {
        if ((int8_t)v < 3)
            v = 1;
        v += 2;
        if (v < limit)
            bat_step = v;
    } else if (keys & KEY_LEFT) {
        if (!((uint8_t)(v - 0xFD) & 0x80))
            v = 0xFE;
        v -= 2;
        if (v >= minus(limit))
            bat_step = v;
    } else
        v = bat_step = 0;
    x = was + v;
    if (x < 0x48) {
        if (game_has & GAME_EXIT) {
            outcome = PASS_LEFT;
            return;
        }
        x = 0x48;
    }
    edge = x + bat_w + bat_gap - 0x20;
    if (edge >= 0xD9) {
        if (game_has & GAME_EXIT) {
            outcome = PASS_LEFT;
            return;
        }
        x -= edge - 0xD9;
    }
    bat_dx = was - x;
    bat_x = x;
    /* With no place for a shot the ghost moves, seen or not. */
    if (bat_has & BAT_LASER ? !shot_new() : !(bat_has & BAT_GHOST))
        return;
    if (bat_x == ghost_x)
        return;
    v = bat_x - ghost_x;
    if (bat_x > ghost_x)
        ghost_x = v >= 0x30 ? bat_x - 0x2F : ghost_x + 2;
    else
        ghost_x = v < 0xD0 ? bat_x + 0x2F : ghost_x - 2;
}

static void bat_aliens(void)
{
    alien_t *a = aliens;
    uint8_t n, left = bat_x - 20, right = bat_x + bat_w + bat_gap - 4;

    for (n = aliens_n; n; --n, ++a)
        if (a->flags & 0x80 && a->x >= left && a->x < right && a->y >= 0xA8 && a->y < 0xC0) {
            if (boss == BOSS_DOH)
                outcome = PASS_LOST;
            else
                alien_hit(a);
            return;
        }
}

static void exit_step(void)
{
    exit_light += 3;
    if (exit_light >= 0x22)
        exit_light = 0x19;
}

/* ---- a pass ---- */

uint8_t pass(void)
{
    outcome = PASS_ON;
    movers_look();
    shots_move();
    if (outcome)
        return outcome;
    if (door)
        door_step();
    aliens_turn();
    shine_step();
    back_step();
    if (pills[0].type)
        pill_move(&pills[0]);
    if (pills[1].type)
        pill_move(&pills[1]);
    if (game_has & GAME_EXIT)
        exit_step();
    if (game_has & GAME_STREAM)
        stream_step();
    bat_twin();
    movers_move();
    aliens_move();
    balls_move();
    if (outcome)
        return outcome;
    bat_move();
    if (outcome)
        return outcome;
    bat_aliens();
    if (outcome)
        return outcome;
    if (game_has & GAME_RESIZE)
        resize_step();
    if (bat_has & BAT_SCROLL)
        ++scrolls;
    if (!--timer) {
        if (speed < 6)
            ++speed;
        timer = (uint16_t)speed << 8;
    }
    if (boss == BOSS_FIRST && !(timer & 3)) {
        if (boss_colour == 0x42)
            boss_colour = 0x44;
        --boss_colour;
        colour_box(5 * 32 + 15, 10, 6, boss_colour);
    }
    return PASS_ON;
}

/* While a bat comes in or breaks up. */
void still_step(void)
{
    movers_look();
    if (boss == BOSS_DOH)
        doh_step();
    bat_twin();
}

uint8_t leave_step(void)
{
    exit_step();
    bat_twin();
    if (bat_x < 0xA0)
        --bat_x;
    else
        ++bat_x;
    return bat_x >= 0x20;
}

void leave_points(void)
{
    uint8_t n = hits_left;

    do
        points(1, 0);
    while (--n);
}
