CC = gcc
CFLAGS = -Wall -std=c99

TARGET = myMonitoringTool

SRC = main.c # parser.c table.c proc.c output.c
OBJ = $(SRC:.c=.o) # Object file creator 

HEADERS = parser.h # table.h proc.h output.h

# Default
all: $(TARGET)

# Linking stage
$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $@

# Making sure the object files are upadted wchenever the c files 
# are updated
%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

.PHONY: dist
dist:
	tar -czf myMonitoringTool.tar.gz $(SRC) $(HEADERS) Makefile README.md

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