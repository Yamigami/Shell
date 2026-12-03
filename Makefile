CC = gcc
CFLAGS = -Wall -Wextra -Iinclude
LDLIBS = -lpsapi
SRC = src/main.c src/console.c src/parser.c src/executor.c src/builtins.c src/utils.c
OBJ = $(SRC:.c=.o)
TARGET = shell.exe

${TARGET}: ${OBJ}
	${CC} ${CFLAGS} -o $@ $^ ${LDLIBS}

clean:
	rm -f ${OBJ} ${TARGET}
