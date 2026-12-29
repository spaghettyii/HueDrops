#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>

#define COLORS_NUM 6

// binary masks for special drops collected in make move
// sample use:
//  smask_t special = SPECIAL_EMPTY;
//  makeMove(move, board, game, &special);
//
//  if (special & SPECIAL_SHUFFLE)
//      shuffle(board);
typedef enum {SPECIAL_EMPTY=0U, SPECIAL_SHUFFLE=1U, SPECIAL_KEY=2U, SPECIAL_LOCK=4U} smask_t;

// RANDOM used when parsing board
typedef enum {BLANK=0, RED=1, BLUE=2, CYAN=3, GREEN=4, YELLOW=5, PURPLE=6, RANDOM=7} color_t;
typedef enum {EMPTY, NORMAL, LOCK, KEY, SHUFFLE} dropType_t;

color_t char2color (char c) {
    switch (c) {
    case 'r': return RED; break;
    case 'b': return BLUE; break;
    case 'c': return CYAN; break;
    case 'g': return GREEN; break;
    case 'y': return YELLOW; break;
    case 'p': return PURPLE; break;
    case '/': return BLANK; break;
    case 'l': return RANDOM; break;
    default: fprintf(stderr, "invalid char for color received: %c\n", c); return BLANK; break;
    }
}

char color2char (color_t c) {
    switch (c) {
    case RED: return 'r'; break;
    case BLUE: return 'b'; break;
    case CYAN: return 'c'; break;
    case GREEN: return 'g'; break;
    case YELLOW: return 'y'; break;
    case PURPLE: return 'p'; break;
    case BLANK: return '/'; break;
    case RANDOM: return 'l'; break;
    default: return '?'; break;
    }
}

int color2index (color_t c) {
    switch (c) {
    case RED: return 0; break;
    case BLUE: return 1; break;
    case CYAN: return 2; break;
    case GREEN: return 3; break;
    case YELLOW: return 4; break;
    case PURPLE: return 5; break;
    default: return 6; break; // this should never happen
    }
}

color_t getRandColor(void)
{
    return (color_t)(rand() % COLORS_NUM + 1);
}

#endif
