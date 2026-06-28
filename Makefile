CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c17 -O2
OBJS = mysh.o parse.o exec.o builtins.o util.o
all: mysh
mysh: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

%.o: %.c %.h
	$(CC) $(CFLAGS) -c $<
mysh.o: mysh.c parse.h exec.h builtins.h util.h
parse.o: parse.c parse.h util.h
exec.o: exec.c exec.h parse.h util.h
builtins.o: builtins.c builtins.h util.h
util.o: util.c util.h
clean:
	rm -f $(OBJS) mysh
