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