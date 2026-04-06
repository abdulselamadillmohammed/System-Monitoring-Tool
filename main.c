// main.c

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <string.h>
#include <sys/wait.h>

#include "monitor.h"
#include "parser.h"
#include "proc.h"
#include "output.h"

static volatile sig_atomic_t sigint_received = 0;

void handle_sigint(int signum) {
    (void)signum;
    sigint_received = 1;
}

int install_parent_singals() {
    if (singal(SIGINT, handle_sigint) == SIG_ERR) return -1;

    if (signal(SIGTSTP, SIG_IGN) == SIG_ERR) return -1;

    return 0;
}

int install_child_signals() {
    if (signal(SIGINT, SIG_IGN) == SIG_ERR) return -1;

    if (signal(SIGTSTP, SIG_IGN) == SIG_ERR) return -1;

    return 0;
}

int ask_to_quit(int prompt_row) {
    char answer[8];

    move_cursor(prompt_row, 1);
    clear_to_eol();
    printf("Do you want to quit the program? (y/n): ");
    fflush(stdout);

    if (fgets(answer, sizeof(answer), stdin) == NULL) {
        return 1;
    }

    sigint_received = 0;

    move_cursor(prompt_row, 1);
    clear_to_eol();

    return (answer[0] == 'y' || answer[0] == 'Y');
}

int read_message(int fd, void *buf, int bytes) {
    int total = 0;
    int n;
    char *p = buf;

    while (total < bytes) {
        n = read(fd, p + total, bytes - total);

        if (n <= 0) return -1;
        
        total += n;
    }

    return 0;
}

pid_t start_worker(Config *cfg, void (*worker)(Config *, int), int p[2]) {
    pid_t pid;

    if (pipe(p) == -1) {
        return -1;
    }

    pid = fork();

    if (pid < 0) {
        close(p[0]);
        close(p[1]);
        return -1;
    }

    if (pid == 0) {
        close(p[0]);

        worker(cfg, p[1]);

        close(p[1]);
        exit(0);
    }

    close(p[1]);

    return pid;
}

void stop_child(pid_t pid) {
    if (pid > 0) kill(pid, SIGTERM);
}

void wait_child(pid_t pid) {
    if (pid > 0) waitpid(pid, NULL, 0);
    
}

void close_pipe_read_end(int p[2]) {
    if (p[0] >= 0) {
        close(p[0]);
        p[0] = -1;
    }
}

int main(int argc, char **argv){
    Config cfg = {20, 500000, 0, 0, 0};

    Graph memg = {0};
    Graph cpug = {0};

    int mem_pipe[2] = {-1, -1};
    int cpu_pipe[2] = {-1, -1};
    int users_pipe[2] = {-1, -1};

    pid_t mem_pid = -1;
    pid_t cpu_pid = -1;
    pid_t users_pid = -1;

    int row;
    int height;
    int axis_col;
    int point_left;
    int users_title_row;
    int users_list_row;
    int prompt_row;
    int s;
    int quit_now;
    int exit_status;

    char mem_top_label[32];
    char mem_bot_label[32];

    if (parse_args(argc, argv, &cfg) != 0) {
        return EXIT_FAILURE;
    }

    if (install_parent_signals() == -1) {
        fprintf(stderr, "Error: could not install signal handlers\n");
        return EXIT_FAILURE;
    }

    clear_screen();

    row = 1;
    height = 10;
    axis_col = 8;
    point_left = axis_col + 2;
    users_title_row = 0;
    users_list_row = 0;
    quit_now = 0;
    exit_status = EXIT_SUCCESS;

    return 0;
}