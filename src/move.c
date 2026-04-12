#include <stdlib.h>
#include <ctype.h>
#include "move.h"
#include "board.h"

static int is_white_piece(char piece) {
    return piece >= 'A' && piece <= 'Z';
}

static int is_black_piece(char piece) {
    return piece >= 'a' && piece <= 'z';
}

static int is_same_side(char a, char b) {
    if (a == '.' || b == '.') {
        return 0;
    }

    if (is_white_piece(a) && is_white_piece(b)) {
        return 1;
    }

    if (is_black_piece(a) && is_black_piece(b)) {
        return 1;
    }

    return 0;
}

static int is_path_clear_straight(int from_row, int from_col, int to_row, int to_col) {
    int row_step = 0;
    int col_step = 0;
    int row, col;

    if (from_row == to_row) {
        col_step = (to_col > from_col) ? 1 : -1;
    } else if (from_col == to_col) {
        row_step = (to_row > from_row) ? 1 : -1;
    } else {
        return 0;
    }

    row = from_row + row_step;
    col = from_col + col_step;

    while (row != to_row || col != to_col) {
        if (get_piece(row, col) != '.') {
            return 0;
        }
        row += row_step;
        col += col_step;
    }

    return 1;
}

static int is_path_clear_diagonal(int from_row, int from_col, int to_row, int to_col) {
    int row_step;
    int col_step;
    int row, col;

    if (abs(to_row - from_row) != abs(to_col - from_col)) {
        return 0;
    }

    row_step = (to_row > from_row) ? 1 : -1;
    col_step = (to_col > from_col) ? 1 : -1;

    row = from_row + row_step;
    col = from_col + col_step;

    while (row != to_row && col != to_col) {
        if (get_piece(row, col) != '.') {
            return 0;
        }
        row += row_step;
        col += col_step;
    }

    return 1;
}

static int is_valid_pawn_move(int from_row, int from_col, int to_row, int to_col, int white_turn) {
    char target = get_piece(to_row, to_col);
    int row_diff = to_row - from_row;
    int col_diff = to_col - from_col;

    if (white_turn) {
        if (col_diff == 0 && row_diff == -1 && target == '.') {
            return 1;
        }

        if (from_row == 6 && col_diff == 0 && row_diff == -2 &&
            target == '.' && get_piece(5, from_col) == '.') {
            return 1;
        }

        if ((col_diff == -1 || col_diff == 1) && row_diff == -1 && is_black_piece(target)) {
            return 1;
        }
    } else {
        if (col_diff == 0 && row_diff == 1 && target == '.') {
            return 1;
        }

        if (from_row == 1 && col_diff == 0 && row_diff == 2 &&
            target == '.' && get_piece(2, from_col) == '.') {
            return 1;
        }

        if ((col_diff == -1 || col_diff == 1) && row_diff == 1 && is_white_piece(target)) {
            return 1;
        }
    }

    return 0;
}

static int is_valid_rook_move(int from_row, int from_col, int to_row, int to_col) {
    if (from_row != to_row && from_col != to_col) {
        return 0;
    }

    return is_path_clear_straight(from_row, from_col, to_row, to_col);
}

static int is_valid_knight_move(int from_row, int from_col, int to_row, int to_col) {
    int row_diff = abs(to_row - from_row);
    int col_diff = abs(to_col - from_col);

    return (row_diff == 2 && col_diff == 1) || (row_diff == 1 && col_diff == 2);
}

static int is_valid_bishop_move(int from_row, int from_col, int to_row, int to_col) {
    if (abs(to_row - from_row) != abs(to_col - from_col)) {
        return 0;
    }

    return is_path_clear_diagonal(from_row, from_col, to_row, to_col);
}

static int is_valid_queen_move(int from_row, int from_col, int to_row, int to_col) {
    if (from_row == to_row || from_col == to_col) {
        return is_path_clear_straight(from_row, from_col, to_row, to_col);
    }

    if (abs(to_row - from_row) == abs(to_col - from_col)) {
        return is_path_clear_diagonal(from_row, from_col, to_row, to_col);
    }

    return 0;
}

static int is_valid_king_move(int from_row, int from_col, int to_row, int to_col) {
    int row_diff = abs(to_row - from_row);
    int col_diff = abs(to_col - from_col);

    return row_diff <= 1 && col_diff <= 1;
}

int is_valid_move(int from_row, int from_col, int to_row, int to_col, int white_turn) {
    char piece = get_piece(from_row, from_col);
    char target = get_piece(to_row, to_col);
    char lower_piece;

    if (from_row < 0 || from_row > 7 || from_col < 0 || from_col > 7 ||
        to_row < 0 || to_row > 7 || to_col < 0 || to_col > 7) {
        return 0;
    }

    if (from_row == to_row && from_col == to_col) {
        return 0;
    }

    if (piece == '.') {
        return 0;
    }

    if (white_turn && !is_white_piece(piece)) {
        return 0;
    }

    if (!white_turn && !is_black_piece(piece)) {
        return 0;
    }

    if (is_same_side(piece, target)) {
        return 0;
    }

    lower_piece = (char)tolower((unsigned char)piece);

    switch (lower_piece) {
        case 'p':
            return is_valid_pawn_move(from_row, from_col, to_row, to_col, white_turn);
        case 'r':
            return is_valid_rook_move(from_row, from_col, to_row, to_col);
        case 'n':
            return is_valid_knight_move(from_row, from_col, to_row, to_col);
        case 'b':
            return is_valid_bishop_move(from_row, from_col, to_row, to_col);
        case 'q':
            return is_valid_queen_move(from_row, from_col, to_row, to_col);
        case 'k':
            return is_valid_king_move(from_row, from_col, to_row, to_col);
        default:
            return 0;
    }
}