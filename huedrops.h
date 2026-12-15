#include <stdlib.h>
#include <stdbool.h>

#define MAXHEIGHT 16
#define MAXWIDTH 16

typedef enum {BLANK, RED, BLUE, CYAN, GREEN, YELLOW, PURPLE} color_t;
typedef enum {EMPTY, NORMAL, LOCK, KEY, SHUFFLE} dropType_t;

typedef struct drop {
    color_t color;
    dropType_t dropType;
    bool controlled;
} drop_t;

typedef struct board {
    // initial metadata
    short w, h;
    short startX, startY;

    // actual iterating data
    drop_t drops[MAXHEIGHT][MAXWIDTH]; // 2D array of drops
} board_t;

typedef struct game {
    short moveNumber;
    int score;
} gameState_t;
