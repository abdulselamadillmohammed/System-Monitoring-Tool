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

// Closes the write end of the pipe and terminates the worker 
// process.
// Uses _exit to avoid flushing shared buffers after fork.
void exit_worker(int write_fd, int status) {
    close(write_fd);
    _exit(status);
}

// Writes exactly 'count' bytes to fd, handling partial 
// writes and EINTR.
// Returns 0 on success, -1 on failure.
int write_all(int fd, void *buffer, int count) { 
    char *ptr = (char *)buffer;   
    int total_written = 0;
    
    while (total_written < count) { 
        ssize_t n = write(fd, ptr + total_written, count - total_written);

        // Retry if interrupted by signal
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

// Reads a single CPU time snapshot from /proc/stat 
// into CpuSample.
// Returns 0 on success, -1 on failure, 1 if sample is NULL.
int read_cpu_sample(CpuSample *sample) {
    FILE *fp;
    char line[256];

    if (sample == NULL) return 1;

    fp = fopen("/proc/stat", "r");
    if (!fp) return -1;

    // Read first line: aggregate CPU stats
    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        return -1;
    }

    fclose(fp);

    // Parse CPU time fields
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

// Returns total CPU time (sum of all fields).
unsigned long long cpu_total_time(CpuSample *sample){
    return sample->user + sample->nice + sample->system + 
    sample->idle + sample->iowait + sample->irq + sample->softirq;
}

// Returns CPU time excluding idle (i.e., active usage time).
unsigned long long cpu_used_time(CpuSample *sample){
    return cpu_total_time(sample) - sample->idle;
}

// Retrieves system memory usage using sysinfo and converts to GB.
// Outputs used and total memory via pointers.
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

// Rounds a double GB value up to nearest integer (ceiling).
int round_up_gb(double total_gb) {
    int as_int = (int)total_gb;

    if ((double)as_int < total_gb) 
        as_int++;

    return as_int;
}

// Sleeps for given microseconds using nanosleep.
// Handles interruptions (EINTR) by resuming remaining time.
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

// Measures CPU usage over a time interval (tdelay in microseconds).
// Computes delta between two samples and outputs percentage used.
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

    // Validate monotonic increase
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

// Builds a formatted snapshot of active user sessions
// using utmpx.
// Writes into buffer with size bounds checking.
int build_users_snapshot(char *buffer, int size) {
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
            // Detect error vs end of entries
            if (errno != 0) {
                status = -1;
            }
            break;
        }

        // Only include active user processes
        if (entry->ut_type != USER_PROCESS) {
            continue;
        }

        remaining = size - used;
        if (remaining <= 0) {
            status = -1;
            break;
        }

         // Format with host if available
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

        // Detect truncation or formatting error
        if (written < 0 || written >= remaining) {
            status = -1;
            break;
        }

        used += written;
    }

    endutxent();
    return status;
}

// Worker process: periodically collects memory usage and 
// sends via pipe.
// Writes a MemoryMessage per sample.
void run_memory_worker(Config *cfg, int write_fd) {
    for (int s = 0; s < cfg->samples; s++) {
        MemoryMessage msg;

        msg.ok = 0;
        msg.used_gb = 0.0;
        msg.total_gb = 0.0;

        if (delay_usec(cfg->tdelay) == 0 && get_memory_gb(&msg.used_gb, &msg.total_gb) == 0) {
            msg.ok = 1;
        }

        if (write_all(write_fd, &msg, sizeof(msg)) != 0) {
            exit_worker(write_fd, EXIT_FAILURE);
        }
    }

    exit_worker(write_fd, EXIT_SUCCESS);
}

// Worker process: measures CPU usage and sends results 
// via pipe.
// Each sample computes usage over cfg->tdelay interval.
void run_cpu_worker(Config *cfg, int write_fd) {
    for (int s = 0; s < cfg->samples; s++) {
        CpuMessage msg;

        msg.ok = 0;
        msg.usage_percent = 0.0;

        if (measure_cpu_usage_percent(cfg->tdelay, &msg.usage_percent) == 0) {
            msg.ok = 1;
        }

        if (write_all(write_fd, &msg, sizeof(msg)) != 0) {
            exit_worker(write_fd, EXIT_FAILURE);
        }
    }

    exit_worker(write_fd, EXIT_SUCCESS);
}

// Worker process: collects active user session snapshot and 
// sends via pipe.
// Each sample includes formatted user login data.
void run_users_worker(Config *cfg, int write_fd) {
    for (int s = 0; s < cfg->samples; s++) {
        UsersMessage msg;

        msg.ok = 0;
        msg.text[0] = '\0';
        
        if (delay_usec(cfg->tdelay) == 0 &&
            build_users_snapshot(msg.text, sizeof(msg.text)) == 0) {
            msg.ok = 1;
        }

        if (write_all(write_fd, &msg, sizeof(msg)) != 0) {
            exit_worker(write_fd, EXIT_FAILURE);
        }
    }

    exit_worker(write_fd, EXIT_SUCCESS);
}