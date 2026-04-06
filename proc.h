// proc.h

#ifndef PROC_H
#define PROC_H

#include "monitor.h"

#define USERS_TEXT_MAX 8192

typedef struct {
    int ok;
    double used_gb;
    double total_gb;
} MemoryMessage;

typedef struct {
    int ok;
    double usage_percent;
} CpuMessage;

typedef struct {
    int ok;
    char text[USERS_TEXT_MAX];
} UsersMessage;

int get_memory_gb(double *used_gb, double *total_gb);
int round_up_gb(double total_gb);
int delay_usec(int usec);
int measure_cpu_usage_percent(int tdelay, double *percent_out);
void build_users_snapshot(char *buffer, int16_t size); 

void run_memory_worker(Config *cfg, int write_fd);
void run_cpu_worker(Config *cfg, int write_fd);
void run_users_worker(Config *cfg, int write_fd);

#endif