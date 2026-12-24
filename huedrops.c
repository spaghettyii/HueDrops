//
// huedrops.c - Core logic that runs hue drops
//
// Interact with: huedrops -t <boardfile.lvl> -m <mode> -s <seed>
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
    game->targetColor = color2char((color_t)(rand() % COLORS_NUM + 1));
    return;
}

// O(WH) checking every value
int setControlledColor(color_t color, board_t *board)
{
    int controlCount = 0;
    for (int i = 0; i < board->h; i++) {
        for (int j = 0; j < board->w; j++) {
            if (board->drops[i][j].controlled) {
                board->drops[i][j].color = color;
                controlCount++;
            }
        }
    }
    return controlCount;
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
    color_t prevColor = board->drops[board->startX][board->startY].color;
    int controlCount = setControlledColor(color, board);
    // calculate set of next controlled by:
    //  1. running BFS
    //  2. doing a frontier calcualtion algorithm
    //  3. smth else idk
    int newCount = 0;
    int totalNewCount = 0;
    while ((newCount = getNextControlledSet(color, board)) != 0) {
        totalNewCount += newCount;
    }

    // Update game stats
    if (game->moveNumber != 0) { // don't need to do in first move of the game
        board->colorCount[color2index(prevColor)] -= controlCount;
    }
    board->colorCount[color2index(color)] += controlCount;

    if (totalNewCount < 5) {
        game->score += totalNewCount * 100;
    } else if (totalNewCount < 10) {
        game->score += totalNewCount * 200;
    } else if (totalNewCount >= 10) {
        game->score += totalNewCount * 500;
    }

    game->moveNumber++;
    return;
}

void normalMode(board_t *board)
{
    gameState_t game;
    initGame(&game);

    char targetColor = game.targetColor;
    while (true) {
        printBoard(board);
        printf("What move do you play? (one of r, g, b, y, c, p)\n");
        printf("Target: %c\n", targetColor);
        printf("Move %d: ", game.moveNumber + 1);

        char input;
        scanf(" %c", &input); // space needed for buffer management

        // make move
        color_t move = char2color(input);
        if (move != BLANK && move != RANDOM) {
            makeMove(move, board, &game);
        }

        // check for end conditions
        if (board->colorCount[color2index(char2color(targetColor))] == board->dropCount) { // win!
            printf("You win!\n");
            break;
        }
        if (game.moveNumber == MAXMOVES || board->colorCount[color2index(char2color(targetColor))] == 0) { // fail/impossible to win
            printf("You lose :(\n");
            break;
        }
    }

    printf("Final score is: %d\n", game.score);
    return;
}

// only sets color and returns set amount
int setControlledCopy(color_t color, board_t *inBoard, board_t *outBoard)
{
    short w = inBoard->w, h = inBoard->h;
    int sum = 0;
    for (int i = 0; i < h; i++) {
        for (int j = 0; j < w; j++) {
            outBoard->drops[i][j].controlled = inBoard->drops[i][j].controlled;
            if (inBoard->drops[i][j].controlled) {
                outBoard->drops[i][j].color = color;
                sum++;
            } else {
                outBoard->drops[i][j].color = inBoard->drops[i][j].color;
            }
        }
    }
    return sum;
}

// returns max point
// moveNum ranges from 0~MAXMOVES-1
int computePrediction(board_t *boards, stack_t *moveStack, stack_t *bestStack, int moveNum)
{
    if (moveNum == MAXMOVES) {
        return 0;
    }

    color_t prevColor = inBoard->drops[inBoard->startY][inBoard->startX].color;
    int maxScore = 0;
    for (color_t currMove = RED; currMove <= PURPLE; currMove++) {
        if (currMove == prevColor) continue; // TODO: remove when shuffle implemented

        push(moveStack, currMove);
        int controlCount = setControlledCopy(currMove, boards[moveNum], boards[moveNum+1]);

        // again, have to find a better way to get the next controlled set
        int newCount = 0;
        int totalNewCount = 0;
        while ((newCount = getNextControlledSet(currMove, boards[moveNum+1])) != 0) {
            totalNewCount += newCount;
        }

        // Update game stats
        if (moveNum != 0) { // don't need to do in first move of the game
            boards[moveNum+1]->colorCount[color2index(prevColor)] -= controlCount;
        }
        boards[moveNum+1]->colorCount[color2index(currMove)] += controlCount;

        int score;
        if (totalNewCount < 5) {
            score = totalNewCount * 100;
        } else if (totalNewCount < 10) {
            score = totalNewCount * 200;
        } else if (totalNewCount >= 10) {
            score = totalNewCount * 500;
        }

        score += computePrediction(boards, moveStack, bestStack, moveNum+1);
        if (score > maxScore) {
            maxScore = score;
        }

        color_t topMove = pop(moveStack);
        if (topMove != currMove) { // uhh what
            fprintf(stderr, "uhh what\n");
            exit(1);
        }
    }

    return maxScore;
}

void computerMode(board_t *board)
{
    board_t boards[MAXMOVES]; // known value so we fuck it and ball

    // HOLY terrible code
    for (int i = 0; i < MAXMOVES; i++) { // initialize the boards
        boards[i].w = board->w;
        boards[i].h = board->h;
        boards[i].startX = board->startX;
        boards[i].startY = board->startY;
        boards[i].dropCount = board->dropCount;
        for (int j = 0; j < COLORS_NUM; j++) {
            boards[i].colorCount[j] = board->colorCount[j];
        }
        for (int j = 0; j < board->h; j++) {
            for (int k = 0; k < board->w; k++) {
                boards[i].drops[j][k].dropType = board->drops[j][k].dropType;
            }
        }
    }

    // how does a computer check for moves? Stack of moves?
    // Should be a recursive loop for every move number with early termination
    // I'm making a stack interface
    for (color_t currMove = RED; currMove <= PURPLE; currMove++) {
        // Do I make a copy of the board? thats kinda very expensive // I may need an undo move
        // stack of moves, check if win or nah
    }
    (void)board;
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
        computerMode(&board);
    }

    fclose(boardf);
    return 0;
}
