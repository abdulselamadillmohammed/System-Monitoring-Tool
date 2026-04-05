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

void draw_graph_frame(Graph *graph) {
    if (graph == NULL) {
        return;
    }

    for (int r = 0; r < graph->height; r++){
        move_cursor(graph->graph_top + r, graph->axis_col);
        printf("|");
    }

    move_cursor(graph->graph_top + graph->height - 1, graph->axis_col + 1);
    for (int i = 0; i < graph->width + 1; i++) {
        printf("-");
    }

    move_cursor(graph->graph_top, 1);
    printf("%s", graph->unit_label_bottom);

    fflush(stdout);
}