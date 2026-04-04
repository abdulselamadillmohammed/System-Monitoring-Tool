// proc.h

#ifndef PROC_H
#define PROC_H

#include <stdio.h>
#include "monitor.h"

int get_memory_gb(double *used_gb, double *total_gb);
int round_up_gb(double total_gb);

int read_cpu_times(unsigned long long *idle_out, unsigned long long *total_out);
double cpu_usage_percent(CpuState *state);

void print_users_list(FILE *out);
int delay_usec(int usec);

#endif