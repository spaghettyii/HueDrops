#ifndef HUEDROPS_H
#define HUEDROPS_H

#include <stdlib.h>
#include <stdbool.h>

#include "board.h"

#define MAXMOVES 10
#define DEFAULT_SEED 67

typedef struct game { // highkey useless
    int score;
    short moveNumber;
    color_t targetColor;
} gameState_t;

#endif
