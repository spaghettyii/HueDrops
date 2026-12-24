#ifndef STACK_H
#define STACK_H

#include <stdio.h>
#include <stdlib.h>

#include "huedrops.h" // MAXMOVES
#include "utils.h" // color_t

typedef struct {
    color_t array[MAXMOVES];
    short top;
} color_stack_t;

color_t pop(color_stack_t *s)
{
    if (s->top <= 0) // stack is empty
        return BLANK;
    return s->array[--(s->top)];
}

int push(color_stack_t *s, color_t c)
{
    if (s->top > MAXMOVES) // stack is full
        return -1; // failure
    s->array[s->top++] = c;
    return 0;
}

void printStack(color_stack_t *s)
{
    if (s->top < -1) { // stack is empty
        printf("printStack: stack is empty\n");
        return;
    }

    printf("stack top:\n");
    for (int i = s->top - 1; i >= 0; i--) {
        printf("%c\n", color2char(s->array[i]));
    }
    printf("stack bottom\n");
    return;
}

// makes a deep copy of stack
void copyStack(color_stack_t *in, color_stack_t *out)
{
    out->top = in->top;
    for (int i = 0; i < MAXMOVES; i++) {
        out->array[i] = in->array[i];
    }
    return;
}

#endif
