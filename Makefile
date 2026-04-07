CC = gcc
CFLAGS = -Wall -std=c99 -D_POSIX_C_SOURCE=200809L

TARGET = myMonitoringTool

SRC = main.c parser.c proc.c output.c
OBJ = $(SRC:.c=.o)

HEADERS = monitor.h parser.h proc.h output.h

# Default
all: $(TARGET)

# Linking stage
$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $@

# Making sure the object files are updated whenever the c files
# or headers are updated
%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

.PHONY: dist
dist:
	tar -czf myMonitoringTool.tar.gz $(SRC) $(HEADERS) Makefile README.md Flowchart.pdf

.PHONY: clean
clean:
	rm -f $(OBJ) $(TARGET) myMonitoringTool.tar.gz

.PHONY: help
help:
	@echo "Available commands:"
	@echo "make       - build the project"
	@echo "make clean - remove object files and executable"
	@echo "make dist  - package source files"
	@echo "make help  - show this message"