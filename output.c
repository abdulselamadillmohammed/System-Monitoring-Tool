// output.c

#include <stdio.h>
#include "output.h"

void move_cursor(int row, int col) {
    printf("\033[%d;%dH", row, col);
}

void clear_screen() {
    printf("\033[2J\033[H");
}

void clear_to_eol() {
    printf("\033[K");
}

void clear_from_cursor_down() {
    printf("\033[J");
}

void draw_graph_frame(Graph *graph) {
    if (graph == NULL) return;

    for (int r = 0; r < graph->height; r++){
        move_cursor(graph->graph_top + r, graph->axis_col);
        printf("|");
    }

    move_cursor(graph->graph_top + graph->height - 1, graph->axis_col + 1);
    for (int i = 0; i < graph->width + 1; i++) {
        printf("-");
    }

    move_cursor(graph->graph_top, 1);
    printf("%s", graph->unit_label_top);

    move_cursor(graph->graph_top + graph->height - 1, 1);
    printf("%s", graph->unit_label_bottom);

    fflush(stdout);
}

void plot_point(Graph *graph, int sample_idx, double value) {
    int row_offset;
    int row;
    int col;
    double frac;
    double raw;

    if (graph == NULL || sample_idx >= graph->width) return;
    if (value < 0.0)  value = 0.0;
    if (value > graph->y_max) value = graph->y_max;

    frac = (graph->y_max <= 0.0) ? 1.0 : (value / graph->y_max);
    raw = (1.0 - frac) * (graph->height - 1);
    row_offset = (int)(raw + 0.5);
    
    row = graph->graph_top + row_offset;
    col = graph->point_left + sample_idx;

    move_cursor(row, col);
    printf("%c", graph->point_char);
    fflush(stdout);
}