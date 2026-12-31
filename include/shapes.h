#ifndef SHAPES_H
#define SHAPES_H

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

void drawCircle(float cx, float cy, float radius, int segments, SDL_Renderer *renderer)
{
    SDL_FPoint points[segments + 1];

    for (int i = 0; i <= segments; i++) {
        float theta = (2.0f * SDL_PI_F * (float)i) / (float)segments;
        points[i].x = cx + radius * SDL_cosf(theta);
        points[i].y = cy + radius * SDL_sinf(theta);
    }

    SDL_RenderLines(renderer, points, segments + 1);
}

#endif
