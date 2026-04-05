// proc.c

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <signal.h>
// #include <sys/sysinfo.h>
// #include <utmpx/h>

#include "proc.h"

typedef struct {
    unsigned long long user;
    unsigned long long nice;
    unsigned long long system;
    unsigned long long idle;
    unsigned long long iowait;
    unsigned long long irq;
    unsigned long long softirq;
} CpuSample;

void exit_worker(int write_fd, int status) {
    close(write_fd);
    _exit(status);
}

int write_all(int fd, void *buffer, int count) { 
    char *ptr = (char *)buffer;   
    int total_written = 0;
    
    while (total_written < count) { 
        ssize_t n = write(fd, ptr + total_written, count - total_written);

        if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        total_written += (int)n;
    }
}

int read_cpu_sample(CpuSample *sample) {
    FILE *fp;
    char line[256];

    if (sample == NULL) return 1;

    fp = fopen("/proc/stat", "r");
    if (!fp) return -1;

    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        return -1;
    }

    fclose(fp);

    if (sscanf(line, "cpu %llu %llu %llu %llu %llu %llu %llu",
                &sample->user,
               &sample->nice,
               &sample->system,
               &sample->idle,
               &sample->iowait,
               &sample->irq,
               &sample->softirq) != 7) 
        
        return -1;

    return 0;
}

unsigned long long cpu_total_time(CpuSample *sample){
    return sample->user + sample->nice + sample->system + 
    sample->idle + sample->iowait + sample->irq + sample->softirq;
}

unsigned long long cpu_used_time(CpuSample *sample){
    return cpu_total_time(sample) - sample->idle;
}

int round_up_gb(double total_gb) {
    int as_int = (int)total_gb;

    if ((double)as_int < total_gb) 
        as_int++;

    return as_int;
}