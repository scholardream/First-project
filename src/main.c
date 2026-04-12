#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "board.h"
#include "move.h"

#define MAX_INPUT_LEN 32
#define MAX_HISTORY 512
#define MAX_NOTATION_LEN 16

static int is_white_piece(char piece) {
    return piece >= 'A' && piece <= 'Z';
}

static int is_black_piece(char piece) {
    return piece >= 'a' && piece <= 'z';
}

static int square_to_coords(char file_char, char rank_char, int *row, int *col) {
    file_char = (char)tolower((unsigned char)file_char);

    if (file_char < 'a' || file_char > 'h') {
        return 0;
    }

    if (rank_char < '1' || rank_char > '8') {
        return 0;
    }

    *col = file_char - 'a';
    *row = 8 - (rank_char - '0');

    return 1;
}

static void print_move_history(int move_count, char history[][MAX_NOTATION_LEN]) {
    int i;

    if (move_count == 0) {
        return;
    }

    printf("\nMoves:\n");
    for (i = 0; i < move_count; i += 2) {
        printf("%d. %s", i / 2 + 1, history[i]);
        if (i + 1 < move_count) {
            printf(" %s", history[i + 1]);
        }
        printf("\n");
    }
}

static int parse_simple_notation(
    const char *input,
    int white_turn,
    int *from_row,
    int *from_col,
    int *to_row,
    int *to_col,
    char *normalized
) {
    char clean[MAX_INPUT_LEN];
    int len = 0;
    int i;
    char piece_letter;
    char target_file, target_rank;
    char expected_piece;
    int found = 0;
    int candidate_row = -1;
    int candidate_col = -1;

    /* 去掉空白和末尾的 + # ! ? */
    for (i = 0; input[i] != '\0' && len < MAX_INPUT_LEN - 1; i++) {
        char c = input[i];

        if (isspace((unsigned char)c)) {
            continue;
        }

        if (c == '+' || c == '#' || c == '!' || c == '?') {
            continue;
        }

        clean[len++] = c;
    }
    clean[len] = '\0';

    if (strcmp(clean, "O-O") == 0 || strcmp(clean, "0-0") == 0 ||
        strcmp(clean, "O-O-O") == 0 || strcmp(clean, "0-0-0") == 0) {
        return -3;
    }

    if (len == 2) {
        /* 兵走法，例如 e4 */
        piece_letter = 'P';
        target_file = clean[0];
        target_rank = clean[1];
    } else if (len == 3) {
        /* 子力走法，例如 Nf6 */
        piece_letter = (char)toupper((unsigned char)clean[0]);
        target_file = clean[1];
        target_rank = clean[2];

        if (piece_letter != 'K' && piece_letter != 'Q' &&
            piece_letter != 'R' && piece_letter != 'B' &&
            piece_letter != 'N') {
            return 0;
        }
    } else {
        return 0;
    }

    if (!square_to_coords(target_file, target_rank, to_row, to_col)) {
        return 0;
    }

    expected_piece = white_turn ? piece_letter : (char)tolower((unsigned char)piece_letter);

    for (i = 0; i < 64; i++) {
        int row = i / 8;
        int col = i % 8;
        char piece = get_piece(row, col);

        if (piece != expected_piece) {
            continue;
        }

        if (white_turn && !is_white_piece(piece)) {
            continue;
        }

        if (!white_turn && !is_black_piece(piece)) {
            continue;
        }

        if (is_valid_move(row, col, *to_row, *to_col, white_turn)) {
            if (found) {
                /* 出现多个来源，说明这个简化记法不够区分 */
                return -2;
            }
            found = 1;
            candidate_row = row;
            candidate_col = col;
        }
    }

    if (!found) {
        return -1;
    }

    *from_row = candidate_row;
    *from_col = candidate_col;

    if (piece_letter == 'P') {
        snprintf(normalized, MAX_NOTATION_LEN, "%c%c",
                 (char)tolower((unsigned char)target_file), target_rank);
    } else {
        snprintf(normalized, MAX_NOTATION_LEN, "%c%c%c",
                 piece_letter,
                 (char)tolower((unsigned char)target_file),
                 target_rank);
    }

    return 1;
}

int main(void) {
    char input[MAX_INPUT_LEN];
    char history[MAX_HISTORY][MAX_NOTATION_LEN];
    int move_count = 0;
    int white_turn = 1;

    init_board();

    while (1) {
        int from_row, from_col, to_row, to_col;
        char notation[MAX_NOTATION_LEN];
        int parse_result;

        print_board();
        print_move_history(move_count, history);

        if (white_turn) {
            printf("\nWhite's turn");
        } else {
            printf("\nBlack's turn");
        }

        printf(" (example: e4, Nf6, Bc4)\n");
        printf("Type 'quit' to exit\n");
        printf("> ");

        if (scanf("%31s", input) != 1) {
            printf("Invalid input.\n");
            break;
        }

        if (strcmp(input, "quit") == 0) {
            printf("Game ended.\n");
            break;
        }

        parse_result = parse_simple_notation(
            input,
            white_turn,
            &from_row, &from_col,
            &to_row, &to_col,
            notation
        );

        if (parse_result == -3) {
            printf("Castling is not supported yet.\n");
            continue;
        }

        if (parse_result == -2) {
            printf("Ambiguous move. This simplified notation cannot decide which piece to move.\n");
            continue;
        }

        if (parse_result == -1) {
            printf("No legal piece can make that move.\n");
            continue;
        }

        if (parse_result == 0) {
            printf("Invalid notation. Use forms like e4, Nf6, Bc4.\n");
            continue;
        }

        if (!move_piece(from_row, from_col, to_row, to_col)) {
            printf("Move failed.\n");
            continue;
        }

        if (move_count < MAX_HISTORY) {
            strcpy(history[move_count], notation);
            move_count++;
        }

        white_turn = !white_turn;
    }

    return 0;
}