/* The rules of the game: what happens in each pass of the original's loop.
 *
 * Portable C that knows nothing of the screen. The drawing reads this state and
 * never changes it. docs/map.md has the rules in words. test/rules/ compares
 * this code with the original, pass by pass, so the records have the bytes of
 * the original in the same order.
 */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

typedef struct { uint8_t flags, x, xf, y, yf, angle; } ball_t;
#define BALL_FREE   0x80            /* not held by the bat */
#define BALL_THERE  0x40            /* without it: comes back when y is 0 */

typedef struct { uint8_t flags, x, y; } mover_t;
#define MOVER_RIGHT  0x01
#define MOVER_GOES   0x02
#define MOVER_WAITS  0x04           /* until a ball hits it */
#define MOVER_BREAKS 0x08
#define MOVER_THERE  0x80           /* a broken one goes on without it: unseen, but it stops shots */

typedef struct { uint8_t flags, x, y; } shot_t;
typedef struct { uint8_t type, x, y; } pill_t;      /* type: the kind x 16 */

typedef struct {
    uint8_t flags, x, y;
    uint8_t frame, frames, first;   /* its picture: see docs/map.md */
    uint8_t beat, way;              /* a hopper's way is its speed. A boss's shot has 256ths of x there */
    uint16_t at;                    /* the cell that it looked at last. A boss's shot: its speed in x */
} alien_t;
#define ALIEN_IN     0x01
#define ALIEN_WHOLE  0x02           /* else it bursts */
#define ALIEN_WALKS  0x04
#define ALIEN_LEFT   0x08
#define ALIEN_THERE  0x80

enum { BALLS = 16, MOVERS = 8, SHOTS = 12, PILLS = 2, ALIENS = 7, COLUMNS = 11, ROWS = 16, BRICKS = 176, CELLS = 768 };

/* What the bat has. */
#define BAT_TWIN     0x01
#define BAT_GHOST    0x02
#define BAT_CATCH    0x04
#define BAT_CLOSES   0x08
#define BAT_OPENS    0x10
#define BAT_LASER    0x20
#define BAT_DISRUPT  0x40
#define BAT_SCROLL   0x80
/* What the round has. */
#define GAME_EXIT    0x01
#define GAME_STREAM  0x02
#define GAME_MEGA    0x40
#define GAME_RESIZE  0x80

#define BOSS_FIRST   1
#define BOSS_DOH     3

extern ball_t balls[BALLS];
extern uint8_t half_x[BALLS], half_y[BALLS];    /* where a ball was in the middle of the pass */
extern uint16_t ball_steps[32];                 /* of each angle: in y, then in x, in 256ths */
extern mover_t movers[MOVERS];
extern shot_t shots[SHOTS];
extern pill_t pills[PILLS];
extern alien_t aliens[ALIENS];
/* A cell of 8 x 8 has a colour of the original, and that says what is there: one
 * of the two colours of the ground, or an obstacle. */
extern uint8_t cells[CELLS];
extern uint8_t dark, light;                     /* the two */
extern uint8_t bricks[BRICKS];                  /* a row starts at the right */
extern uint8_t looks[BRICKS];                   /* 0 ground, 1 a brick, 2 a hard brick */
extern uint8_t aliens_n, aliens_kind, movers_n;
extern uint8_t bat_x, bat_w, bat_pic, bat_dx, bat_gap, bat_has, ghost_x, bat_step;
extern uint8_t game_has, boss, hits_left, speed, keys, hold;
extern uint16_t timer;
extern uint8_t round_, lives, score[3], best[6], round_shown;
extern uint8_t door_pic, door_pic_x;            /* how far a door is open: 3, 6, 9, 12 or 15, and which one */
extern uint8_t door, door_x, exit_light, boss_colour, mouth, mouth_wait, scrolls;
extern uint8_t boss_fades;                      /* set when a boss breaks up. The drawing clears it */
extern uint8_t outcome;

/* Tests read these. */
extern uint8_t combo, spread, fire_wait, fire_rate, pill_next, resize_wait;
extern uint16_t resize_at, next_at;
extern uint8_t next_left, seed_x, seed_y, seed_angle, seed_at;
enum { SHINES = 100, BACKS = 20 };
typedef struct { uint8_t wait, brick; uint16_t cell; } back_t;
extern uint16_t shines[SHINES];
extern uint8_t shines_n, backs_n;
extern back_t backs[BACKS];

enum { PASS_ON, PASS_LOST, PASS_LEFT, PASS_WON };

/* The program gives these. */
uint8_t orig8(uint16_t a);          /* a byte of the original's memory at its start */
uint8_t keys_read(void);            /* KEY_* */
#define KEY_RIGHT 1
#define KEY_LEFT  2
#define KEY_FIRE  4
uint8_t chance(void);               /* a random byte */
void effect(uint8_t n);

void rules_start(void);             /* once, when the original's bytes are there */
void game_new(uint8_t again);       /* again: the round where the last game ended */
void round_next(void);              /* the next round, by where the bat is */
void bat_new(void);                 /* before the pictures of the bat that comes in */
void bat_set(uint8_t n);            /* picture n of the bat, with its width */
void bat_ready(void);
void still_step(void);              /* while a bat comes in or breaks up */
void shine_step(void);
uint8_t pass(void);                 /* PASS_* */
uint8_t leave_step(void);           /* the bat goes out at a side. 0 at the end */
void leave_points(void);
void points(uint8_t high, uint8_t low);

#endif
