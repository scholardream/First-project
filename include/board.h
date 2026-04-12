#ifndef BOARD_H
#define BOARD_H

void init_board(void);
void print_board(void);

char get_piece(int row, int col);
void set_piece(int row, int col, char piece);

int move_piece(int from_row, int from_col, int to_row, int to_col);

#endif