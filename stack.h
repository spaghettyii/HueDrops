#ifndef STACK_H
#define STACK_H

#include <stdio.h>
#include <stdlib.h>

#include "utils.h" // color_t
#include "huedrops.h" // MAXMOVES

typedef struct {
    color_t array[MAXMOVES];
    short top;
} color_stack_t;

typedef struct {
    int x;
    int y;
} drop_coord_t;

typedef struct {
    drop_coord_t array[MAXWIDTH * MAXHEIGHT];
    short top;
} drop_stack_t;

drop_coord_t dropPop(drop_stack_t *t)
{
    if (t->top <= 0) // stack is empty
        return (drop_coord_t){-1, -1};
    return t->array[--(t->top)];
}

int dropPush(drop_stack_t *t, drop_coord_t x)
{
    if (t->top > MAXWIDTH * MAXHEIGHT) // stack is full
        return -1;
    t->array[t->top++] = x;
    return 0;
}

drop_coord_t dropPeek(drop_stack_t *t)
{
    if (t->top <= 0) // stack is empty
        return (drop_coord_t){-1, -1};
    return t->array[t->top];
}

int dropGetSize(drop_stack_t *t)
{
    return t->top;
}

void printDropStack(drop_stack_t *t)
{
    if (t->top < -1) { // stack is empty
        printf("printDropStack: drop stack is empty\n");
        return;
    }

    printf("drop stack top:\n");
    for (int i = t->top - 1; i >= 0; i--) {
        printf("x: %d, y: %d\n", t->array[i].x, t->array[i].y);
    }
    printf("drop stack bottom\n");
    return;
}

void copyDropStack(drop_stack_t *in, drop_stack_t *out)
{
    out->top = in->top;
    for (int i = 0; i < MAXWIDTH * MAXHEIGHT; i++) {
        out->array[i] = in->array[i];
    }
    return;
}

color_t colorPop(color_stack_t *s)
{
    if (s->top <= 0) // stack is empty
        return BLANK;
    return s->array[--(s->top)];
}

int colorPush(color_stack_t *s, color_t c)
{
    if (s->top > MAXMOVES) // stack is full
        return -1; // failure
    s->array[s->top++] = c;
    return 0;
}

void printColorStack(color_stack_t *s)
{
    if (s->top < -1) { // stack is empty
        printf("printColorStack: color stack is empty\n");
        return;
    }

    printf("color stack top:\n");
    for (int i = s->top - 1; i >= 0; i--) {
        printf("%c\n", color2char(s->array[i]));
    }
    printf("color stack bottom\n");
    return;
}

// makes a deep copy of stack
void copyColorStack(color_stack_t *in, color_stack_t *out)
{
    out->top = in->top;
    for (int i = 0; i < MAXMOVES; i++) {
        out->array[i] = in->array[i];
    }
    return;
}

#endif
