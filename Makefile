CC = gcc
CFLAGS = -Wall -Wextra -Iinclude
SRC = src/main.c src/console.c src/parser.c src/executor.c src/builtins.c
OBJ = $(SRC:.c=.o)
TARGET = shell.exe

${TARGET}: ${OBJ}
	${CC} ${CFLAGS} -o $@ $^

clean:
	rm -f ${OBJ} ${TARGET}
