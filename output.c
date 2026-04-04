#include <stdio.h>
#include "output.h"

void move_cursor(int row, int col) {
    printf("\033[%d;%dH", row, col);
}

void clear_screen(void) {
    printf("\033[2J\033[H");
}

void clear_to_eol(void) {
    printf("\033[K");
}

void clear_from_cursor_down(void) {
    printf("\033[J");
}