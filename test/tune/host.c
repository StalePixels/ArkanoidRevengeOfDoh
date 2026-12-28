/* Plays a log of the original with src/tune/, and compares the AY after each step. */
#include <stdio.h>
#include <string.h>
#include "tune/tune.h"

uint8_t music[65536];
static int ours[16], theirs[16];
void ay(uint8_t reg, uint8_t value) { ours[reg & 15] = value; }

int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb"), *in = fopen(argv[2], "r");
    char line[64];
    int a, b, steps = 0, started = 0, i, notes = 0;

    if (argc != 3 || !f || !in || fread(music, 1, 65536, f) != 65536) return 2;
    while (fgets(line, sizeof line, in)) {
        switch (line[0]) {
        case 'S':
        case 'T':
        case 'E':
            if (started) {
                for (i = 0; i < 11; ++i)
                    /* The period of a silent voice does not matter. */
                    if (ours[i] != theirs[i] && (i > 5 || theirs[8 + i / 2])) {
                        printf("step %d: register %d is %d, ours %d\n", steps, i, theirs[i], ours[i]);
                        return 1;
                    }
            }
            if (line[0] == 'S') {
                started = 1;
                tune_step();
                ++steps;
            } else {
                sscanf(line + 1, "%d", &a);
                ++notes;
                if (line[0] == 'T') tune_play((uint8_t)a); else tune_effect((uint8_t)a);
            }
            break;
        case 'A':
            sscanf(line + 1, "%d %d", &a, &b);
            theirs[a & 15] = b;
        }
    }
    printf("%d steps the same, %d tunes and effects\n", steps, notes);
    return 0;
}
