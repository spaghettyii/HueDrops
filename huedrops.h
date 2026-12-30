#ifndef HUEDROPS_H
#define HUEDROPS_H

#include <stdlib.h>
#include <stdbool.h>

#include "utils.h" // color_t

#define MAXHEIGHT 16
#define MAXWIDTH 16
#define MAXMOVES 10
#define DEFAULT_SEED 67

#define TARGET_COLOR BLUE

typedef struct game { // highkey useless
    int score;
    short moveNumber;
    color_t targetColor;
} gameState_t;

#endif
