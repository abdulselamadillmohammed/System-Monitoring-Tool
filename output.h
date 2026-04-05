// output.h

#ifndef OUTPUT_H
#define OUTPUT_H

#include "monitor.h"

void move_cursor(int row, int col);
void clear_screen();
void clear_to_eol();
void clear_from_cursor_down(); 

void draw_graph_frame(Graph *graph);
void plot_point(Graph *graph, int sample_idx, double value);

#endif 