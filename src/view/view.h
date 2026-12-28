/* What the files of bank view share. */
#ifndef VIEW_H
#define VIEW_H

#include "game/game.h"

/* The first of the 8 indexes of a ramp, and black. tools/art/palette.py has them. */
#define RAMP_WHITE    176
#define RAMP_CYAN     192
#define RAMP_MAGENTA  208
#define RAMP_RED      216
#define BLACK         236

/* The address of a pixel of the screen to draw on, in WIN_TO. A row is 256
 * bytes, and 32 rows are in the window. */
uint8_t *pixel_at(uint8_t x, uint8_t y);
void screen_hidden(void);           /* draw on the screen that is not shown */
void screen_show(void);             /* show the screen that was drawn on */
void box_fill(uint8_t x, uint8_t y, uint16_t w, uint8_t h, uint8_t colour);
void letter_draw(uint8_t x, uint8_t y, uint8_t letter, uint8_t ramp);
void pic_draw(uint16_t n, uint8_t x, uint8_t y);
void ground_off(void);
void letters_colours(void);

void sprites_start(void);           /* cuts the pictures in tiles */
void sprites_new(void);             /* no thing was there before */
void sprites_pass(void);
void sprites_make(uint16_t part);

void scores_start(void);

#endif
