//
// huedrops.c - Core logic that runs hue drops
//
// Interact with: huedrops -t <boardfile.lvl>
// for now, game will just create an instance of board state from a file
// and print out what the board looks like

#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>
#include <unistd.h> // getopt
#include <fcntl.h>  // open
#include <string.h> // strerror
#include <errno.h>  // errno

#include "huedrops.h"

void usage()
{
    printf("huedrops -t <boardfile.lvl>\n"
           "Reads and prints out a board from file.");
    return;
}

color_t char2color (char c) {
    switch (c) {
    case 'r': return RED;
    case 'b': return BLUE;
    case 'c': return CYAN;
    case 'g': return GREEN;
    case 'y': return YELLOW;
    case 'p': return PURPLE;
    case '/': return BLANK;
    default: fprintf(stderr, "invalid color in boardfile: %c\n", c); exit(1);
    }
}

// Reads from boardfd and fills in board state to board
// return -1 upon error
//
// Things that need to be parsed:
//  int width, height
//  User (x, y) drop
//
int parseBoard(FILE *boardf, board_t *board)
{
    char *line = NULL;
    size_t n = 0; // some value that getline needs
    short len = 0;

    if ((len = getline(&line, &n, boardf)) == -1) {
        fprintf(stderr, "either file empty or getline error\n");
        return 1;
    }

    printf("%s", line);

    // getting metadata
    // first line should be <width>, <height>, (<startX>, <startY>)
    sscanf(line, "%hd, %hd, (%hd, %hd)\n", &(board->w), &(board->h), &(board->startX),
            &(board->startY));

    // scanning full board
    for (int i = 0; i < board->h; i++) {
        if ((len = getline(&line, &n, boardf)) == -1) {
            fprintf(stderr, "either file empty or getline error\n");
            return 1;
        }
        printf("%s", line);
        if (len != (board->w + 1)) { // including the "\n" character
            fprintf(stderr, "Line %d in file wrong size %hd."
                    "Should be %d\n", i, len, board->w);
            return 1;
        }

        // getting type and color for each drop
        for (int j = 0; j < board->w; j++) {
            color_t dropColor = char2color(line[j]);
            board->drops[i][j].color = dropColor;

            if (dropColor == BLANK) {
                // Note: User color should also be blank in the start
                board->drops[i][j].dropType = EMPTY;
            } else {
                board->drops[i][j].dropType = NORMAL;
            }

            board->drops[i][j].controlled = false;
        }
    }

    // starting user drop
    // user drop looks like '/' in (startX, startY) position, this is normal
    // but color should be set on move 1
    board->drops[board->startY][board->startX].controlled = true;
    board->drops[board->startY][board->startX].dropType = NORMAL;

    // TODO: set special drop types here
    // (LockX, LockY), (KeyX, KeyY), (ShuffleX, ShuffleY)

    return 0;
}

void printBoard()
{

}

int main(int argc, char **argv)
{
    char op;
    char *boardfile;
    while ((op = getopt(argc, argv, "t:")) != -1) {
        switch (op) {
        case 't':
            boardfile = optarg;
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

    board_t board;
    // parseBoard(boardf, &board) returns filled in board struct
    int parseResult = parseBoard(boardf, &board);
    if (parseResult != 0) {
        fprintf(stderr, "huedrops: parseBoard error\n");
        return 1;
    }
    // printBoard() prints out board

    fclose(boardf);
    return 0;
}
