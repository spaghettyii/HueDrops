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
#include <time.h>   // for benchmarking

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
    if (TARGET_COLOR == RANDOM) {
        game->targetColor = getRandColor();
    } else {
        game->targetColor = TARGET_COLOR;
    }
    return;
}

// TODO - add support for other special drops
void shuffle(board_t *board)
{
   int controlled[COLORS_NUM] = {0};
   for (int i = 0; i < board->h; i++) {
        for (int j = 0; j < board->w; j++) {
            drop_t currDrop = board->drops[i][j];
            if (!currDrop.controlled) {
                controlled[color2index(currDrop.color)]++;
            }
        }
    }

   for (int i = 0; i < board->h; i++) {
       for (int j = 0; j < board->w; j++) {
            drop_t *currDrop = &(board->drops[i][j]);
            if (!currDrop->controlled) {
                color_t newColor;
                do {
                    newColor = getRandColor();
                } while (controlled[color2index(newColor)] == 0);
                currDrop->color = newColor;
                controlled[color2index(newColor)]--;
            }
       }
   }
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
// TODO: Needs update for special types
int getNextControlledSet(color_t color, board_t *board)
{
    int totalNewCount = 0;
    int newCount;
    do {
        newCount = 0;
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
        totalNewCount += newCount;
    } while (newCount != 0);

    return totalNewCount;
}

int getNextControlledSetBetter(color_t color, board_t *board, smask_t *special)
{
    drop_stack_t *frontierStack = &(board->frontierStack);

    drop_stack_t newFrontierStack;
    newFrontierStack.top = 0;
    int newCount = 0;

    const int dx[] = {-1, 0, 1, 0};
    const int dy[] = {0, -1, 0, 1};

    while (dropGetSize(frontierStack) > 0) { // getting new frontier
        drop_coord_t currDrop = dropPop(frontierStack);
        int x = currDrop.x, y = currDrop.y;
        bool surrounded = true;

        for (int i= 0; i < 4; i++) {
            int nx = x + dx[i];
            int ny = y + dy[i];

            if (nx < 0 || nx >= board->w || ny < 0 || ny >= board->h) {
                continue;
            }

            drop_t *neighbor = &board->drops[ny][nx];

            if (!neighbor->controlled) {
                if (neighbor->color == color && neighbor->dropType != LOCK) { // these are the new ones
                    neighbor->controlled = true;
                    drop_coord_t coord = {nx, ny};
                    dropPush(frontierStack, coord);
                    newCount++;
                    if (neighbor->dropType == SHUFFLE) {
                        *special |= SPECIAL_SHUFFLE;
                    } else if (neighbor->dropType == KEY) {
                        *special |= SPECIAL_KEY;
                    }
                } else {
                    surrounded = false;
                }
            }
        }

        if (!surrounded) {
            dropPush(&newFrontierStack, currDrop);
        }
    }
    board->frontierStack = newFrontierStack; // copy ts over

    return newCount;
}

// literally just unlock the thing so it's visible next round
void unlock(board_t *board)
{
    board->drops[board->lockY][board->lockX].dropType = NORMAL;
    return;
}

// makeMove - Calculates resulting state from a move from initial state
//
// @param[in] color - Color move
// @param[out] board - board state after move
// @param[out] game - game state after move
// @param[out] special - mask of which special drops got collected
//
void makeMove(color_t color, board_t *board, gameState_t *game, smask_t *special)
{
    color_t prevColor = board->drops[board->startY][board->startX].color;
    int controlCount = setControlledColor(color, board);
    int newCount = getNextControlledSetBetter(color, board, special);

    // Update game stats
    if (game->moveNumber != 0) { // don't need to do in first move of the game
        board->colorCount[color2index(prevColor)] -= controlCount;
    }
    board->colorCount[color2index(color)] += controlCount;

    if (newCount < 5) {
        game->score += newCount * 100;
    } else if (newCount < 10) {
        game->score += newCount * 200;
    } else if (newCount >= 10) {
        game->score += newCount * 500;
    }

    game->moveNumber++;
    return;
}

void normalMode(board_t *board)
{
    gameState_t game;
    initGame(&game);

    color_t targetColor = game.targetColor;
    while (true) {
        printBoard(board);
        printf("What move do you play? (one of r, g, b, y, c, p)\n");
        printf("Target: %c\n", color2char(targetColor));
        printf("Move %d: ", game.moveNumber + 1);

        char input;
        scanf(" %c", &input); // space needed for buffer management

        // make move
        color_t move = char2color(input);
        smask_t special = SPECIAL_EMPTY;
        if (move != BLANK && move != RANDOM) {
            makeMove(move, board, &game, &special);
        }

        // check for end conditions
        if (board->colorCount[color2index(targetColor)] == board->dropCount) { // win!
            printf("You win!\n");
            int bonusPoints = (MAXMOVES - game.moveNumber) * 100;
            game.score += bonusPoints + 1000;
            break;
        }
        if (game.moveNumber == MAXMOVES || board->colorCount[color2index(targetColor)] == 0) { // fail/impossible to win
            printf("You lose :(\n");
            break;
        }

        // check for special conditions
        if (special & SPECIAL_SHUFFLE) {
            shuffle(board);
        }
        if (special & SPECIAL_KEY) {
            unlock(board);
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
    for (color_t i = RED; i <= PURPLE; i++) {
        outBoard->colorCount[color2index(i)] = inBoard->colorCount[color2index(i)];
    }
    copyDropStack(&(inBoard->frontierStack), &(outBoard->frontierStack));
    return sum;
}

int bestScore;

// returns max point
// moveNum ranges from 0~MAXMOVES-1
// current board: boards[moveNum]
void computePrediction(board_t *boards, color_stack_t *moveStack, color_stack_t *bestStack, color_t targetColor, int moveNum, int currScore)
{
    if (moveNum == MAXMOVES || boards[moveNum].colorCount[color2index(targetColor)] == 0) { // fail/impossible to win
        return;
    }

    if (boards[moveNum].colorCount[color2index(targetColor)] == boards[moveNum].dropCount) { // win!!
        // final score calculations
        int bonusPoints = (MAXMOVES - moveNum) * 100;
        currScore += bonusPoints + 1000;
        if (currScore > bestScore) {
            bestScore = currScore;
            copyColorStack(moveStack, bestStack);
        }
        return;
    }

    color_t prevColor = boards[moveNum].drops[boards[moveNum].startY][boards[moveNum].startX].color;
    for (color_t currMove = RED; currMove <= PURPLE; currMove++) {
        colorPush(moveStack, currMove);
        smask_t special; // TODO: add support here
        int controlCount = setControlledCopy(currMove, &(boards[moveNum]), &boards[moveNum+1]);
        // int totalNewCount = getNextControlledSet(currMove, &(boards[moveNum+1]));
        int totalNewCount = getNextControlledSetBetter(currMove, &(boards[moveNum+1]), &special);

        if (totalNewCount == 0) { // undo move and do next color as this move did nothing
            if (colorPop(moveStack) != currMove) {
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

        int score = 0;
        if (totalNewCount < 5) {
            score = totalNewCount * 100;
        } else if (totalNewCount < 10) {
            score = totalNewCount * 200;
        } else if (totalNewCount >= 10) {
            score = totalNewCount * 500;
        }

        // Special Drops
        if (special & SPECIAL_SHUFFLE) {
            shuffle(&(boards[moveNum+1]));
        }

        computePrediction(boards, moveStack, bestStack, targetColor, moveNum+1, score + currScore);

        // "undo" move
        color_t topMove = colorPop(moveStack);
        if (topMove != currMove) { // uhh what
            fprintf(stderr, "popped move is not currMove\n");
            exit(1);
        }

        if (moveNum != 0) {
            boards[moveNum+1].colorCount[color2index(prevColor)] += controlCount;
        }
        boards[moveNum+1].colorCount[color2index(currMove)] -= controlCount;
    }

    return;
}

void computerMode(board_t *board)
{
    board_t boards[MAXMOVES + 1]; // + 1 because we have 0 as initial and MAXMOVES amount of moves means getting to MAXMOVES index
    bestScore = 0;

    // honestly, considering there's only so many moves at a time, this is not bad
    // Pre-initialization O(MAXMVOES * (COLORS_NUM + h * w))
    for (int i = 0; i <= MAXMOVES; i++) { // initialize the boards
        boards[i].w = board->w;
        boards[i].h = board->h;
        boards[i].startX = board->startX;
        boards[i].startY = board->startY;
        boards[i].lockX = board->lockX;
        boards[i].lockY = board->lockY;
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
        copyDropStack(&(board->frontierStack), &(boards[i].frontierStack));
    } // works don't worry about it omg i feel so stupid

    // printf("calculating best move sequence on board:\n");
    // printBoard(board);

    color_t targetColor = TARGET_COLOR;
    if (TARGET_COLOR == RANDOM) {
        targetColor = getRandColor();
    }
    // printf("target color: %c\n", color2char(targetColor));

    color_stack_t moveStack, bestStack;
    moveStack.top = 0;
    computePrediction(boards, &moveStack, &bestStack, targetColor, 0, 0);
    printf("best stack with score %d\n", bestScore);
    printColorStack(&bestStack);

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
            if (mode != 1 && mode != 2 && mode != 3) {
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
    printDropStack(&(board.frontierStack));
    printf("size: %d\n", dropGetSize(&(board.frontierStack)));

    if (mode == 1) {
        normalMode(&board);
    } else if (mode == 2) {
        computerMode(&board);
    } else if (mode == 3) {
        struct timespec start, end;
        const int iterations = 10000;
        computerMode(&board);

        clock_gettime(CLOCK_MONOTONIC, &start);
        for (int i = 0; i < iterations; i++) {
            computerMode(&board);
        }
        clock_gettime(CLOCK_MONOTONIC, &end);

        double elapsed_ns = (end.tv_sec - start.tv_sec) * 1e9 + (end.tv_nsec - start.tv_nsec);
        printf("Average time: %.6f ms\n", (elapsed_ns / iterations) / 1.e6);
    }

    fclose(boardf);
    return 0;
}
