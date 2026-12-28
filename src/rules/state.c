/* The state of the rules, in main memory, where every bank can read it. */
#include "rules/rules.h"

ball_t balls[BALLS];
uint8_t half_x[BALLS], half_y[BALLS];
uint16_t ball_steps[32];
mover_t movers[MOVERS];
shot_t shots[SHOTS];
pill_t pills[PILLS];
alien_t aliens[ALIENS];
uint8_t cells[CELLS];
uint8_t dark, light;
uint8_t bricks[BRICKS], looks[BRICKS];
uint8_t aliens_n, aliens_kind, movers_n;
uint8_t bat_x, bat_w, bat_pic, bat_dx, bat_gap, bat_has, ghost_x, bat_step;
uint8_t game_has, boss, hits_left, speed, keys, hold;
uint16_t timer;
uint8_t round_, lives, score[3], best[6], round_shown;
uint8_t door_pic, door_pic_x;
uint8_t door, door_x, exit_light, boss_colour, mouth, mouth_wait, scrolls;
uint8_t boss_fades, outcome;
uint8_t combo, spread, fire_wait, fire_rate, pill_next, resize_wait;
uint16_t resize_at, next_at;
uint8_t next_left, seed_x, seed_y, seed_angle, seed_at;

/* Hard bricks that shine, by the cell of their left half, and bricks that come back. */
uint16_t shines[SHINES];
back_t backs[BACKS];
uint8_t shines_n, backs_n;
