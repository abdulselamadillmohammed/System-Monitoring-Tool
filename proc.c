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

void exit_worker(int write_fd, int status) {
    close(write_fd);
    _exit(status);
}