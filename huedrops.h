#ifndef HUEDROPS_H
#define HUEDROPS_H

#include <stdlib.h>
#include <stdbool.h>

typedef enum {BLANK, RED, BLUE, CYAN, GREEN, YELLOW, PURPLE} color_t;
typedef enum {EMPTY, NORMAL, LOCK, KEY, SHUFFLE} dropType_t;

typedef struct drop {
    color_t color;
    dropType_t dropType;
    bool controlled;
} drop_t;

typedef struct game {
    short moveNumber;
    int score;
} gameState_t;

#endif
