#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>

color_t char2color (char c) {
    switch (c) {
    case 'r': return RED;
    case 'b': return BLUE;
    case 'c': return CYAN;
    case 'g': return GREEN;
    case 'y': return YELLOW;
    case 'p': return PURPLE;
    case '/': return BLANK;
    default: fprintf(stderr, "invalid color in boardfile: %c\n", c); exit(1);
    }
}

char color2char (color_t c) {
    switch (c) {
    case RED: return 'r';
    case BLUE: return 'b';
    case CYAN: return 'c';
    case GREEN: return 'g';
    case YELLOW: return 'y';
    case PURPLE: return 'p';
    case BLANK: return '/';
    default: return '?';
    }
}

#endif
