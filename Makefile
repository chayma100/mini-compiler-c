CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99 -g
TARGET  = compiler
SRCS    = main.c lexer.c parser.c semantic.c codegen.c

$(TARGET): $(SRCS) compiler.h
	$(CC) $(CFLAGS) -o $@ $(SRCS)

clean:
	rm -f $(TARGET)

.PHONY: clean
