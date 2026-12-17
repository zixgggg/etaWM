CC=gcc
LIB=-l X11 -l inih
BIN=etawm
SRC=src/main.c src/atom.c src/window.c src/etawm.c src/workspace.c
etawm:$(SRC)
	${CC} $(SRC) -o ${BIN} ${LIB}
