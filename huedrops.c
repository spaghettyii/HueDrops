//
// huedrops.c - Core logic that runs hue drops
//
// Interact with: huedrops -t <boardfile.lvl>
// for now, game will just create an instance of board state from a file
// and print out what the board looks like

#include <stdio.h>
#include <stdlib.h> // rand
#include <getopt.h>
#include <unistd.h> // getopt
#include <fcntl.h>  // open
#include <string.h> // strerror
#include <errno.h>  // errno

#include "huedrops.h"
#include "board.h"
#include "utils.h"

void usage()
{
    printf("huedrops -t <boardfile.lvl> -m <mode> -s <seed>\n"
           "Brief - Reads and prints out a board from file.\n"
           "Options:\n"
           "    -t : path to tracefile\n"
           "    -m : 1 for normal play, 2 for engine play\n"
           "    -s : seed for the random boards\n");
    return;
}

void initGame(gameState_t *game)
{
    game->moveNumber = 0;
    game->score = 0;
    return;
}

// O(WH) checking every value
void setControlledColor(color_t color, board_t *board)
{
    for (int i = 0; i < board->h; i++) {
        for (int j = 0; j < board->w; j++) {
            if (board->drops[i][j].controlled)
                board->drops[i][j].color = color;
        }
    }
    return;
}

// returns # of new things in set
int getNextControlledSet(color_t color, board_t *board)
{
    int newCount = 0;
    // Note: this traversal allows for left->right + up->down grouping in one go
    //       but doesn't allow for other way grouping in one go, forcing this algorithm
    //       to run multiple times until newCount = 0;
    for (int i = 0; i < board->h; i++) {
        for (int j = 0; j < board->w; j++) {
            if (board->drops[i][j].color == color           // equal color
             && !(board->drops[i][j].controlled)            // not controlled
             && (((j != 0) && board->drops[i][j-1].controlled)           // left
              || ((j != board->w - 1) && board->drops[i][j+1].controlled) // right
              || ((i != 0) && board->drops[i-1][j].controlled)           // up
              || ((i != board->h - 1) && board->drops[i+1][j].controlled))) // down
            {
                // add this jawn to the control set
                board->drops[i][j].controlled = true;
                newCount++;
            }
        }
    }

    return newCount;
}

// makeMove - Calculates resulting state from a move from initial state
//
// @param[in] color - Color move
// @param[out] board - board state after move
// @param[out] game - game state after move
//
void makeMove(color_t color, board_t *board, gameState_t *game)
{
    // set all current controlled to color
    setControlledColor(color, board);
    // calculate set of next controlled by:
    //  1. running BFS
    //  2. doing a frontier calcualtion algorithm
    //  3. smth else idk
    int newCount = 0;
    int totalCount = 0;
    while ((newCount = getNextControlledSet(color, board)) != 0) {
        printf("newCount %d\n", newCount);
        totalCount += newCount;
    }

    // Update game stats
    game->moveNumber++;
    if (newCount < 5) {
        game->score += totalCount * 100;
    } else if (newCount < 10) {
        game->score += totalCount * 200;
    } else if (newCount >= 10) {
        game->score += totalCount * 500;
    }
    return;
}

void normalMode(board_t *board)
{
    gameState_t game;
    initGame(&game);

    while (true) {
        printBoard(board);
        printf("What move do you play? (one of r, g, b, y, c, p)\n");

        char input;
        scanf(" %c", &input);

        color_t move = char2color(input);
        if (move != BLANK) {
            makeMove(move, board, &game);
        }
        if (game.moveNumber == MAXMOVES) {
            break;
        }
    }

    printf("Final score is: %d\n", game.score);
    return;
}

int main(int argc, char **argv)
{
    char op;
    char *boardfile;
    int mode = 0; // mode 1 == I solve, mode 2 == Computah
    board_t board;
    short seed = DEFAULT_SEED;

    while ((op = getopt(argc, argv, "t:m:s:")) != -1) {
        switch (op) {
        case 't':
            boardfile = optarg;
            break;
        case 'm':
            mode = strtol(optarg, NULL, 10);
            if (mode != 1 && mode != 2) {
                usage();
                return 0;
            }
            break;
        case 's':
            seed = (short)strtol(optarg, NULL, 10);
            break;
        case '?':
        default:
            usage();
            return 0;
        }
    }

    FILE *boardf;
    if ((boardf = fopen(boardfile, "r")) == NULL) {
        fprintf(stderr, "huedrops: %s\n", strerror(errno));
        return 1;
    }

    srand(seed);
    int parseResult = parseBoard(boardf, &board);
    if (parseResult != 0) {
        fprintf(stderr, "huedrops: parseBoard error\n");
        return 1;
    }

    if (mode == 1) {
        normalMode(&board);
    } else if (mode == 2) {
        // computerMode();
    }

    fclose(boardf);
    return 0;
}
