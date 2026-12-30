#ifndef BOARD_H
#define BOARD_H

#include <stdio.h>

#include "utils.h"
#include "stack.h"
#include "huedrops.h"

typedef struct drop {
    color_t color;
    dropType_t dropType;
    bool controlled;
} drop_t;

typedef struct board {
    // metadata
    short w, h;
    short startX, startY;
    short lockX, lockY;
    int dropCount;
    int colorCount[COLORS_NUM]; // color set

    drop_stack_t frontierStack;

    // actual iterating data
    drop_t drops[MAXHEIGHT][MAXWIDTH]; // 2D array of drops
} board_t;

void printCounts(board_t *board)
{
    printf("colorCount:\n");
    for (color_t i = RED; i <= PURPLE; i++) {
        printf("color %c count %d\n", color2char(i), board->colorCount[color2index(i)]);
    }
    return;
}

// Reads from boardfd and fills in board state to board
// return -1 upon error
//
// Things that need to be parsed:
//  int width, height
//  User (x, y) drop
//  board (x, y) values (currently not randomized)
int parseBoard(FILE *boardf, board_t *board)
{
    char *line = NULL;
    size_t n = 0; // some value that getline needs
    short len = 0;

    if ((len = getline(&line, &n, boardf)) == -1) {
        fprintf(stderr, "either file empty or getline error\n");
        return 1;
    }

    // getting metadata
    // first line should be <width>, <height>, (<startX>, <startY>)
    sscanf(line, "%hd, %hd, (%hd, %hd)\n", &(board->w), &(board->h), &(board->startX),
            &(board->startY));

    int dropCount = 0;
    for (int i = 0; i < COLORS_NUM; i++) {
        board->colorCount[i] = 0;
    }

    // scanning full board
    for (int i = 0; i < board->h; i++) {
        if ((len = getline(&line, &n, boardf)) == -1) {
            fprintf(stderr, "either file empty or getline error\n");
            return 1;
        }
        if (len != (board->w + 1)) { // including the "\n" character
            fprintf(stderr, "Line %d in file wrong size %hd."
                    "Should be %d\n", i, len, board->w);
            return 1;
        }

        // getting type and color for each drop
        for (int j = 0; j < board->w; j++) {
            color_t dropColor = char2color(line[j]);
            if (dropColor == RANDOM) {
                board->drops[i][j].color = getRandColor();
                printf("board has random in [%d][%d]\n", i, j);
            } else {
                board->drops[i][j].color = dropColor;
            }

            if (dropColor == BLANK) {
                // Note: User color should also be blank in the start
                board->drops[i][j].dropType = EMPTY;
            } else {
                board->drops[i][j].dropType = NORMAL;
                board->colorCount[color2index(dropColor)]++;
                dropCount++;
            }

            board->drops[i][j].controlled = false;
        }
    }

    // starting user drop
    // user drop looks like '/' in (startX, startY) position, this is normal
    // but color should be set on move 1
    board->drops[board->startY][board->startX].controlled = true;
    board->drops[board->startY][board->startX].dropType = NORMAL;
    dropCount++; // user drop doesn't get counted
    board->dropCount = dropCount;

    board->frontierStack.top = 0;
    drop_coord_t start = {board->startX, board->startY};
    dropPush(&(board->frontierStack), start);

    printf("right after parseBoard\n");
    printCounts(board);

    // TODO: set special drop types here
    short shuffleX, shuffleY;
    do {
        shuffleX = rand() % board->w;
        shuffleY = rand() % board->h;
    } while ((shuffleX == board->startX && shuffleY == board->startY)
           || board->drops[shuffleY][shuffleX].dropType != NORMAL);
    board->drops[shuffleY][shuffleX].dropType = SHUFFLE;

    short keyX, keyY;
    do {
        keyX = rand() % board->w;
        keyY = rand() % board->h;
    } while ((keyX == board->startX && keyY == board->startY)
           || board->drops[keyY][keyX].dropType != NORMAL);
    board->drops[keyY][keyX].dropType = KEY;

    short lockX, lockY;
    do {
        lockX = rand() % board->w;
        lockY = rand() % board->h;
    } while ((lockX == board->startX && lockY == board->startY)
           || board->drops[lockY][lockX].dropType != NORMAL);
    board->drops[lockY][lockX].dropType = LOCK;
    board->lockX = lockX;
    board->lockY = lockY;

    printf("lock is (%d, %d), key is (%d, %d)\n", lockX, lockY, keyX, keyY);

    return 0;
}

// prints board out
void printBoard(board_t *board)
{
    printf("%d, %d, (%d, %d)\n", board->w, board->h, board->startX, board->startY);
    for (int i = 0; i < board->w; i++) {
        for (int j = 0; j < board->h; j++) {
            printf("%c", color2char(board->drops[i][j].color));
        }
        printf("\n");
    }
    printf("dropCount: %d\n", board->dropCount);
    printCounts(board);
    return;
}


#endif
