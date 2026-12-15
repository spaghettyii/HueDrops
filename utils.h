#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>

typedef enum {BLANK, RED, BLUE, CYAN, GREEN, YELLOW, PURPLE} color_t;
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
    default: return '?'; break;
    }
}

#endif
