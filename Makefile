# Makefile - Lab10: All Labs Combined (WSL/Linux)
# Professional structure: src/ for code, include/ for headers

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -g -Iinclude
TARGET  = lab10_all

SRCS    = src/main.c src/lab5.c src/lab6.c src/lab9.c
OBJS    = $(SRCS:src/%.c=obj/%.o)

all: obj $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^
	@echo "Build OK -> ./$(TARGET)"

obj:
	mkdir -p obj

obj/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

run: all
	./$(TARGET)

clean:
	rm -rf obj $(TARGET)
	rm -rf data
	@echo "Clean OK"

.PHONY: all run clean
