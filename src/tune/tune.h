/* The music and the effects: the original's own data, 50 steps a second. */
#ifndef TUNE_H
#define TUNE_H

#include <stdint.h>

enum { TUNE_START, TUNE_TEXT, TUNE_SCORES, TUNE_BOSS, TUNE_LOST };

/* Page tune, with the page of the music after it. Call them with interrupts off. */
void tune_play(uint8_t n);
void tune_effect(uint8_t n);
void tune_step(void);
void tune_silence(void);

#ifdef TUNE_TEST
extern uint8_t music[];
#define MUSIC(a) music[a]
void ay(uint8_t reg, uint8_t value);
#else
/* The original has it from 0xC000. Here that is 0xE000. */
#define MUSIC(a) (*(const uint8_t *)((a) + 0x2000))
#endif

#endif
