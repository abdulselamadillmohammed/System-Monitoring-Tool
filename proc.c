// proc.c

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <signal.h>
#include <sys/sysinfo.h>
#include <utmpx.h>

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
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        total_written += (int)n;
    }

    return 0;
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

// Get memory in GB
int get_memory_gb(double *used_gb, double *total_gb){
    struct sysinfo info;

    if (sysinfo(&info) != 0) 
        return -1;

    unsigned long long total_bytes =
        (unsigned long long)info.totalram * (unsigned long long)info.mem_unit;
    unsigned long long free_bytes =
        (unsigned long long)info.freeram  * (unsigned long long)info.mem_unit;

    unsigned long long used_bytes = total_bytes - free_bytes;

    *total_gb = total_bytes / (1024.0 * 1024.0 * 1024.0);
    *used_gb  = used_bytes  / (1024.0 * 1024.0 * 1024.0);

    return 0;
}

int round_up_gb(double total_gb) {
    int as_int = (int)total_gb;

    if ((double)as_int < total_gb) 
        as_int++;

    return as_int;
}

int delay_usec(int usec) {
    struct timespec req;
    struct timespec rem;

    if (usec < 0) {
        return -1;
    }

    req.tv_sec = usec / 1000000;
    req.tv_nsec = (long)(usec % 1000000) * 1000L;

    while (nanosleep(&req, &rem) == -1) {
        if (errno != EINTR) {
            return -1;
        }
        req = rem;
    }

    return 0;
}

int measure_cpu_usage_percent(int tdelay, double *percent_out) {
    CpuSample s1;
    CpuSample s2;
    unsigned long long t1;
    unsigned long long t2;
    unsigned long long u1;
    unsigned long long u2;
    unsigned long long delta_t;
    unsigned long long delta_u;

    if (percent_out == NULL) return -1;
    if (read_cpu_sample(&s1) != 0) return -1;
    if (delay_usec(tdelay) != 0) return -1;
    if (read_cpu_sample(&s2) != 0) return -1;

    t1 = cpu_total_time(&s1);
    t2 = cpu_total_time(&s2);
    u1 = cpu_used_time(&s1);
    u2 = cpu_used_time(&s2);

    if (t2 <= t1 || u2 < u1) return -1;

    delta_t = t2 - t1;
    delta_u = u2 - u1;

    if (delta_t == 0) {
        *percent_out = 0.0;
        return 0;
    }

    *percent_out = ((double)delta_u / (double)delta_t) * 100.0;
    return 0;
}


void build_users_snapshot(char *buffer, int size) {
    struct utmpx *entry;
    int used = 0;
    int status = 0;

    if (buffer == NULL || size <= 0) return -1;

    buffer[0] = '\0';
    setutxent();

    while (1) {
        int remaining;
        int written;

        errno = 0;
        entry = getutxent();

        if (entry == NULL) {
            if (errno != 0) {
                status = -1;
            }
            break;
        }

        if (entry->ut_type != USER_PROCESS) {
            continue;
        }

        remaining = size - used;
        if (remaining <= 0) {
            status = -1;
            break;
        }

        if (entry->ut_host[0] != '\0') {
            written = snprintf(buffer + used, remaining,
                               "%-12s %-6s (%s)\n",
                               entry->ut_user,
                               entry->ut_line,
                               entry->ut_host);
        } else {
            written = snprintf(buffer + used, remaining,
                               "%-12s %-6s ()\n",
                               entry->ut_user,
                               entry->ut_line);
        }

        if (written < 0 || written >= remaining) {
            status = -1;
            break;
        }

        used += written;
    }

    endutxent();
    return status;
}

void run_memory_worker(Config *cfg, int write_fd) {
    for (int s = 0; s < cfg->samples; s++) {
        MemoryMessage msg;

        msg.ok = 0;
        msg.used_gb = 0.0;
        msg.total_gb = 0.0;

        if (delay_usec(cfg->tdelay) == 0 && get_memory_gb(&msg.used_gb, &msg.total_gb) == 0) {
            msg.ok = 1;
            fprintf(stderr, "Error: memory information unavailable\\n");
        }

        if (write_all(write_fd, &msg, sizeof(msg)) != 0) {
            exit_worker(write_fd, EXIT_FAILURE);
        }
    }

    exit_worker(write_fd, EXIT_SUCCESS);
}

void run_cpu_worker(Config *cfg, int write_fd) {
    for (int s = 0; s < cfg->samples; s++) {
        CpuMessage msg;

        msg.ok = 0;
        msg.usage_percent = 0.0;

        if (measure_cpu_usage_percent(cfg->tdelay, &msg.usage_percent) == 0) {
            msg.ok = 1;
            fprintf(stderr, "Error: CPU information unavailable from /proc/stat\\n");
        }

        if (write_all(write_fd, &msg, sizeof(msg)) != 0) {
            exit_worker(write_fd, EXIT_FAILURE);
        }
    }

    exit_worker(write_fd, EXIT_SUCCESS);
}

void run_users_worker(Config *cfg, int write_fd) {
    for (int s = 0; s < cfg->samples; s++) {
        UsersMessage msg;

        msg.ok = 0;
        msg.text[0] = '\0';

        if (delay_usec(cfg->tdelay) == 0) {
            build_users_snapshot(msg.text, sizeof(msg.text));
            msg.ok = 1;
            fprintf(stderr, "Error: user session information unavailable\\n");
        }

        if (write_all(write_fd, &msg, sizeof(msg)) != 0) {
            exit_worker(write_fd, EXIT_FAILURE);
        }
    }

    exit_worker(write_fd, EXIT_SUCCESS);
}