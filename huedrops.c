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
#include "stack.h"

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
            int bonusPoints = (MAXMOVES - game.moveNumber) * 100;
            game.score += bonusPoints + 1000;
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
// current board: boards[moveNum]
int computePrediction(board_t *boards, color_stack_t *moveStack, color_stack_t *bestStack, color_t targetColor, int moveNum)
{
    if (moveNum == MAXMOVES || boards[moveNum].colorCount[color2index(targetColor)] == 0) { // fail/impossible to win
        return -10000000; // lose penalty
    }

    if (boards[moveNum].colorCount[color2index(targetColor)] == boards[moveNum].dropCount) { // win!!
        // final score calculations
        int bonusPoints = (MAXMOVES - moveNum) * 100;
        return bonusPoints + 1000;
    }

    printf("    computePrediction moveNum: %d\n", moveNum);
    color_t prevColor = boards[moveNum].drops[boards[moveNum].startY][boards[moveNum].startX].color;
    printf("    prevColor: %c\n", color2char(prevColor));
    int maxScore = 0;
    for (color_t currMove = RED; currMove <= PURPLE; currMove++) {
        if (currMove == prevColor) continue; // TODO: remove when shuffle implemented

        // printf("currBoard:\n");
        // printBoard(&boards[moveNum]);

        push(moveStack, currMove);
        // printStack(moveStack);
        int controlCount = setControlledCopy(currMove, &(boards[moveNum]), &boards[moveNum+1]);

        // again, have to find a better way to get the next controlled set
        int newCount = 0;
        int totalNewCount = 0;
        while ((newCount = getNextControlledSet(currMove, &(boards[moveNum+1]))) != 0) {
            totalNewCount += newCount;
        }

        if (totalNewCount == 0) { // undo move and do next color as it did nothing
            if (pop(moveStack) != currMove) {
                fprintf(stderr, "popped move is not currMove\n");
                exit(1);
            }
            continue;
        }

        // Update game stats
        if (moveNum != 0) { // don't need to do in first move of the game
            boards[moveNum+1].colorCount[color2index(prevColor)] -= controlCount;
        }
        boards[moveNum+1].colorCount[color2index(currMove)] += controlCount;

        // printf("nextBoard:\n");
        // printBoard(&boards[moveNum+1]);

        int score = 0;
        if (totalNewCount < 5) {
            score = totalNewCount * 100;
        } else if (totalNewCount < 10) {
            score = totalNewCount * 200;
        } else if (totalNewCount >= 10) {
            score = totalNewCount * 500;
        }

        score += computePrediction(boards, moveStack, bestStack, targetColor, moveNum+1);
        if (score > maxScore) {
            maxScore = score;
            copyStack(moveStack, bestStack);
            printf("current max score: %d\nwith stack:\n", maxScore);
            printStack(bestStack);
        }

        // "undo" move
        color_t topMove = pop(moveStack);
        if (topMove != currMove) { // uhh what
            fprintf(stderr, "popped move is not currMove\n");
            exit(1);
        }

        if (moveNum != 0) {
            boards[moveNum+1].colorCount[color2index(prevColor)] += controlCount;
        }
        boards[moveNum+1].colorCount[color2index(currMove)] -= controlCount;
    }

    return maxScore;
}

void computerMode(board_t *board)
{
    board_t boards[MAXMOVES + 1]; // + 1 because we have 0 as initial and MAXMOVES amount of moves means getting to MAXMOVES index

    printf("initialization for computerMode\n");
    // HOLY terrible code
    // Maybe have a way to share the w, h, startX, startY fields instead of copying
    for (int i = 0; i <= MAXMOVES; i++) { // initialize the boards
        boards[i].w = board->w;
        boards[i].h = board->h;
        boards[i].startX = board->startX;
        boards[i].startY = board->startY;
        boards[i].dropCount = board->dropCount; // should be initializing correctly
        for (int j = 0; j < COLORS_NUM; j++) {
            boards[i].colorCount[j] = board->colorCount[j];
        }
        for (int j = 0; j < board->h; j++) {
            for (int k = 0; k < board->w; k++) {
                boards[i].drops[j][k].dropType = board->drops[j][k].dropType;
                boards[i].drops[j][k].color = board->drops[j][k].color;
                boards[i].drops[j][k].controlled = false;
            }
        }
        boards[i].drops[board->startY][board->startX].controlled = true;
    } // works don't worry about it

    color_stack_t moveStack, bestStack;
    moveStack.top = 0;
    printf("calculating best move sequence on board:\n");
    printBoard(board);
    color_t targetColor = (color_t)(rand() % COLORS_NUM + 1);
    printf("target color: %c\n", color2char(targetColor));
    int bestScore = computePrediction(boards, &moveStack, &bestStack, targetColor, 0);
    printf("best stack with score %d\n", bestScore);
    printStack(&bestStack);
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
