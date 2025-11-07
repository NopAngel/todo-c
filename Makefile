CC = gcc
BIN = ./bin/todo

all:
	$(CC) ./main.c -o $(BIN)
	$(BIN)
