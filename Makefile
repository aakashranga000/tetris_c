CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra -mwindows
LIBS = -lgdi32 -luser32

all: tetris.exe

tetris.exe: main.c
	$(CC) $(CFLAGS) -o $@ $< $(LIBS)

run: tetris.exe
	./tetris.exe

clean:
	-del /q tetris.exe 2>NUL
