#define SDL_MAIN_USE_CALLBACKS 1  // using callbacks because game is polling based

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
//#include <SDL3_ttf/SDL_ttf.h>   // need to get this for better text fonts
#include <stdio.h>
#include <stdlib.h>

#include "shapes.h"

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
static Uint64 last_time = 0;
const char* title = "HueDrops";

#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600

#define BOARD_WIDTH 400
#define BOARD_HEIGHT 400

#define BOARD_X 50.0f
#define BOARD_Y 100.0f

#define DROP_WIDTH 10
#define DROP_HEIGHT 10

#define NUM_POINTS 500
#define MIN_PIXELS_PER_SECOND 30  /* move at least this many pixels per second. */
#define MAX_PIXELS_PER_SECOND 60  /* move this many pixels per second at most. */

/* (track everything as parallel arrays instead of a array of structs,
   so we can pass the coordinates to the renderer in a single function call.) */

/* Points are plotted as a set of X and Y coordinates.
   (0, 0) is the top left of the window, and larger numbers go down
   and to the right. This isn't how geometry works, but this is pretty
   standard in 2D graphics. */
static SDL_FPoint points[NUM_POINTS];
static float point_speeds[NUM_POINTS];

/* This function runs once at startup. */
SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[])
{
    SDL_SetAppMetadata("HueDrops", "1.0", "com.huedrops");

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    if (!SDL_CreateWindowAndRenderer("HueDrops", WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_RESIZABLE, &window, &renderer)) {
        SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    SDL_SetRenderLogicalPresentation(renderer, WINDOW_WIDTH, WINDOW_HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);

    /* set up the data for a bunch of points. */
    for (int i = 0; i < SDL_arraysize(points); ++i) {
        points[i].x = SDL_randf() * ((float) WINDOW_WIDTH);
        points[i].y = SDL_randf() * ((float) WINDOW_HEIGHT);
        point_speeds[i] = MIN_PIXELS_PER_SECOND + (SDL_randf() * (MAX_PIXELS_PER_SECOND - MIN_PIXELS_PER_SECOND));
    }

    last_time = SDL_GetTicks();

    return SDL_APP_CONTINUE;
}

// filters events
// use SDL_SetEventFilter(EventFilter, NULL); to only listen to these events
// in SDL_AppInit
static bool SDLCALL EventFilter(void *userdata, SDL_Event *event)
{
    switch (event->type) {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            return true;
        default:
            return false;
    }
}

/* This function runs when a new event (mouse input, keypresses, etc) occurs. */
SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    if (event->type == SDL_EVENT_QUIT
     || event->type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        return SDL_APP_SUCCESS;  /* end the program, reporting success to the OS. */
    }
    if (event->type == SDL_EVENT_KEY_DOWN) {
        printf("meow\n");
    }
    return SDL_APP_CONTINUE;
}

void drawDrop(float cx, float cy)
{
    float radius = (BOARD_WIDTH / DROP_WIDTH) / 2 - 2.5f;
    drawCircle(cx, cy, radius, 20, renderer);
}

void drawSnow()
{
    // credits: SDL renderer points example https://examples.libsdl.org/SDL3/renderer/04-points/
    const Uint64 now = SDL_GetTicks();
    const float elapsed = ((float) (now - last_time)) / 1000.0f;  /* seconds since last iteration */

    /* let's move all our points a little for a new frame. */
    for (int i = 0; i < SDL_arraysize(points); ++i) {
        const float distance = elapsed * point_speeds[i];
        points[i].x += distance;
        points[i].y += distance;
        if ((points[i].x >= WINDOW_WIDTH) || (points[i].y >= WINDOW_HEIGHT)) {
            /* off the screen; restart it elsewhere! */
            if (SDL_rand(2)) {
                points[i].x = SDL_randf() * ((float) WINDOW_WIDTH);
                points[i].y = 0.0f;
            } else {
                points[i].x = 0.0f;
                points[i].y = SDL_randf() * ((float) WINDOW_HEIGHT);
            }
            point_speeds[i] = MIN_PIXELS_PER_SECOND + (SDL_randf() * (MAX_PIXELS_PER_SECOND - MIN_PIXELS_PER_SECOND));
        }
    }

    last_time = now;

    /* as you can see from this, rendering draws over whatever was drawn before it. */
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);  /* white, full alpha */
    SDL_RenderPoints(renderer, points, SDL_arraysize(points));  /* draw all the points! */
    /* You can also draw single points with SDL_RenderPoint(), but it's
       cheaper (sometimes significantly so) to do them all at once. */
}

void drawTitle(float x, float y, float scale)
{
    SDL_SetRenderScale(renderer, scale, scale);
    SDL_RenderDebugText(renderer, x, y, title);
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
}

void drawBoard()
{
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
    const SDL_FRect board = {
        BOARD_X - 5.0f,
        BOARD_Y - 5.0f,
        BOARD_WIDTH + 10.0f,
        BOARD_HEIGHT + 10.0f
    };

    SDL_RenderRect(renderer, &board);
}

void drawDrops()
{
    float drawX;
    float drawY;
    float dy = (BOARD_HEIGHT / DROP_HEIGHT) / 2;
    float dx = (BOARD_WIDTH / DROP_WIDTH) / 2;
    for (int i = 1; i <= DROP_HEIGHT; i++)
    {
        drawY = BOARD_HEIGHT * i / DROP_HEIGHT + BOARD_Y - dy;
        for (int j = 1; j <= DROP_WIDTH; j++)
        {
            drawX = BOARD_WIDTH * j / DROP_WIDTH + BOARD_X - dx;
            drawDrop(drawX, drawY);
        }
    }
}

/* This function runs once per frame, and is the heart of the program. */
SDL_AppResult SDL_AppIterate(void *appstate)
{
    // clear screen
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);  /* black, full alpha */
    SDL_RenderClear(renderer);  /* start with a blank canvas. */

    // draw snow
    drawSnow();

    // draw title
    const float scale = 4.0f;
    float x = ((WINDOW_WIDTH / scale) - SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE * SDL_strlen(title)) / 2;
    float y = 10.0f - SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE / 2;
    drawTitle(x, y, scale);

    // draw board
    drawBoard();

    // draw drops
    drawDrops();

    SDL_RenderPresent(renderer);  /* put it all on the screen! */

    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs once at shutdown. */
void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
}
