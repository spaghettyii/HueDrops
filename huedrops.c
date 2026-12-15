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
#include "board.h"
#include "utils.h"

void usage()
{
    printf("huedrops -t <boardfile.lvl>\n"
           "Reads and prints out a board from file.");
    return;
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
    printBoard(&board);

    fclose(boardf);
    return 0;
}
