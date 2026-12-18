#ifndef HUEDROPS_H
#define HUEDROPS_H

#include <stdlib.h>
#include <stdbool.h>

#define MAXMOVES 10
#define DEFAULT_SEED 67
#define COLORS_NUM 6

typedef struct game {
    int colorCount[COLORS_NUM]; // color set
    int score;
    short moveNumber;
    char targetColor;
} gameState_t;

#endif
