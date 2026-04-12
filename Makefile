CC = gcc
CFLAGS = -Wall -Iinclude
SRC = src/main.c src/board.c src/move.c
OUT = chess

all:
	$(CC) $(CFLAGS) $(SRC) -o $(OUT)

run: all
	./$(OUT)

clean:
	rm -f $(OUT)