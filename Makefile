CC=gcc
LIB=-l X11 -l inih
BIN=etawm
SRC=src/main.c src/atom.c
etawm:$(SRC)
	${CC} $(SRC) -o ${BIN} ${LIB}
