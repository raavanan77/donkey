CC=gcc
src=./src/

all:
	$(CC) -o donkeyd $(src)donkeyd.c
	$(CC) -o donkey $(src)donkey.c $(src)utils.c

donkeyd: $(src)donkeyd.c
	$(CC) -g -O0 -Wall -Wextra -o donkeyd $(src)donkeyd.c $(src)utils.c

donkey: $(src)donkey.c
	$(CC) -g -O0 -Wall -Wextra -o donkey $(src)donkey.c $(src)utils.c
