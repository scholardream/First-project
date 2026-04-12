#include <stdio.h>
#include "board.h"

static char board[8][8];

void init_board(void) {
    int row, col;

    for (row = 0; row < 8; row++) {
        for (col = 0; col < 8; col++) {
            board[row][col] = '.';
        }
    }

    /* Black pieces */
    board[0][0] = 'r';
    board[0][1] = 'n';
    board[0][2] = 'b';
    board[0][3] = 'q';
    board[0][4] = 'k';
    board[0][5] = 'b';
    board[0][6] = 'n';
    board[0][7] = 'r';

    for (col = 0; col < 8; col++) {
        board[1][col] = 'p';
    }

    /* White pieces */
    for (col = 0; col < 8; col++) {
        board[6][col] = 'P';
    }

    board[7][0] = 'R';
    board[7][1] = 'N';
    board[7][2] = 'B';
    board[7][3] = 'Q';
    board[7][4] = 'K';
    board[7][5] = 'B';
    board[7][6] = 'N';
    board[7][7] = 'R';
}

void print_board(void) {
    int row, col;

    printf("\n");
    for (row = 0; row < 8; row++) {
        printf("%d ", 8 - row);
        for (col = 0; col < 8; col++) {
            printf("%c ", board[row][col]);
        }
        printf("\n");
    }
    printf("  a b c d e f g h\n");
}

char get_piece(int row, int col) {
    if (row < 0 || row > 7 || col < 0 || col > 7) {
        return '.';
    }
    return board[row][col];
}

void set_piece(int row, int col, char piece) {
    if (row < 0 || row > 7 || col < 0 || col > 7) {
        return;
    }
    board[row][col] = piece;
}

int move_piece(int from_row, int from_col, int to_row, int to_col) {
    char piece;

    if (from_row < 0 || from_row > 7 || from_col < 0 || from_col > 7 ||
        to_row < 0 || to_row > 7 || to_col < 0 || to_col > 7) {
        return 0;
    }

    piece = board[from_row][from_col];

    if (piece == '.') {
        return 0;
    }

    board[to_row][to_col] = piece;
    board[from_row][from_col] = '.';

    return 1;
}