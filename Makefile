# Makefile for the Smart Factory Machine Monitoring System
# Usage:  make        -> compile
#         make run    -> compile and run
#         make clean  -> delete the compiled program

CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -pedantic
TARGET  = SmartFactory
SOURCES = main.c machine.c monitoring.c maintenance.c
HEADERS = machine.h monitoring.h maintenance.h

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(TARGET).exe

.PHONY: all run clean
