#ifndef HUEDROPS_H
#define HUEDROPS_H

#include <stdlib.h>
#include <stdbool.h>

#define MAXMOVES 10
#define DEFAULT_SEED 67

typedef struct game { // highkey useless
    int score;
    short moveNumber;
    char targetColor;
} gameState_t;

#endif
