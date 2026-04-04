#ifndef MONITOR_H    
#define MONITOR_H

typedef struct {
    int samples;
    int tdelay; // microseconds    
    int showMemory;
    int showCPU;
    int showUsers;
} Config;

typedef struct {
    unsigned long long prev_idle;
    unsigned long long prev_total;
    int has_prev;
} CpuState;

typedef struct {
    int title_row;
    int graph_top;
    int axis_col;
    int point_left;
    int width;
    int height;
    double y_max;
    const char *unit_label_top;
    const char *unit_label_bottom;
    char point_char;
} Graph;

#endif
