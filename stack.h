#ifndef STACK_H
#define STACK_H

#include <stdio.h>
#include <stdlib.h>

#include "huedrops.h" // MAXMOVES
#include "utils.h" // color_t

typedef struct {
    color_t array[MAXMOVES];
    short top;
} stack_t;

color_t pop(stack_t *s)
{
    if (top <= -1) // stack is empty
        return BLANK;
    return s->array[top--];
}

int push(stack_t *s, color_t c)
{
    if (top >= MAXMOVES) // stack is full
        return -1; // failure
    s->array[top++] = c;
    return 0;
}

#endif
