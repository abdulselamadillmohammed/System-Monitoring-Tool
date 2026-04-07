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

// Sets up parent process signal handling.
// Ignores SIGTSTP (Ctrl+z) and blocks SIGINT (Ctrl+c) 
// for manual handling.
int install_parent_signals(sigset_t *sigint_set) {
    if (signal(SIGTSTP, SIG_IGN) == SIG_ERR) return -1;

    if (sigemptyset(sigint_set) == -1) return -1;
    if (sigaddset(sigint_set, SIGINT) == -1) return -1;
    if (sigprocmask(SIG_BLOCK, sigint_set, NULL) == -1) return -1;

    return 0;
}

// Checks if SIGINT is pending and consumes it using sigwait.
// Returns 1 if SIGINT received, 0 if not, -1 on error.
int consume_pending_sigint(sigset_t *sigint_set) {
    sigset_t pending;
    int member;
    int sig;

    if (sigpending(&pending) == -1) return -1;

    member = sigismember(&pending, SIGINT);
    if (member == -1) return -1;
    if (member == 0) return 0;

    if (sigwait(sigint_set, &sig) != 0) return -1;
    return (sig == SIGINT);
}

// Prompts user to confirm quitting after SIGINT.
// Returns 1 if user chooses to quit, 0 otherwise.
int ask_to_quit(int prompt_row) {
    char answer[8];

    move_cursor(prompt_row, 1);
    clear_to_eol();
    printf("Do you want to quit the program? (y/n): ");
    fflush(stdout);

    if (fgets(answer, sizeof(answer), stdin) == NULL) {
        return 1;
    }

    move_cursor(prompt_row, 1);
    clear_to_eol();

    return (answer[0] == 'y' || answer[0] == 'Y');
}

// Reads exactly 'bytes' from fd into buffer.
// Handles partial reads and EINTR.
// Returns 0 on success, -1 on failure.
int read_message(int fd, void *buf, int bytes) {
    int total = 0;
    int n;
    char *p = (char *)buf;

    while (total < bytes) {
        n = read(fd, p + total, bytes - total);

        if (n < 0) {
            if (errno == EINTR) { 
                continue;
            }
            return -1;
        }

        if (n == 0) return -1;
        
        total += n;
    }

    return 0;
}

// Creates a pipe and forks a worker process.
// Child runs given worker function and writes to pipe.
// Parent returns child PID and keeps read end.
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
        // Child: close read end and run worker
        close(p[0]);

        worker(cfg, p[1]);

        close(p[1]);
        exit(0);
    }

    // Parent: close write end
    close(p[1]);

    return pid;
}

// Sends SIGTERM to child process if valid PID.
void stop_child(pid_t pid) {
    if (pid > 0) kill(pid, SIGTERM);
}

// Waits for child process to terminate.
void wait_child(pid_t pid) {
    if (pid > 0) waitpid(pid, NULL, 0);
    
}

// Closes read end of pipe and marks it invalid.
void close_pipe_read_end(int p[2]) {
    if (p[0] >= 0) {
        close(p[0]);
        p[0] = -1;
    }
}

// Parses arguments, initializes UI, spawns workers,
// collects data via pipes, and updates terminal display 
// in real time.
int main(int argc, char **argv){
    // Default configuration: 20 samples, 500ms delay, all displays off
    Config cfg = {20, 500000, 0, 0, 0};

    // Graph configs for memory and CPU
    Graph memg = {0};
    Graph cpug = {0};

    // Pipes for IPC with worker processes
    int mem_pipe[2] = {-1, -1};
    int cpu_pipe[2] = {-1, -1};
    int users_pipe[2] = {-1, -1};

    // Worker process IDs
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

    sigset_t sigint_set;

    // Parse command-line arguments into cfg
    if (parse_args(argc, argv, &cfg) != 0) {
        return EXIT_FAILURE;
    }

    // Install signal handling for controlled SIGINT behavior
    if (install_parent_signals(&sigint_set) == -1) {
        fprintf(stderr, "Error: could not install signal handlers\n");
        return EXIT_FAILURE;
    }

    // Clear terminal for fresh UI rendering
    clear_screen();

    // Layout parameters for graphs and output regions
    row = 1;
    height = 10;
    axis_col = 8;
    point_left = axis_col + 2;
    users_title_row = 0;
    users_list_row = 0;
    quit_now = 0;
    exit_status = EXIT_SUCCESS;

    // Display configuration at top
    move_cursor(row++, 1);
    printf("Samples: %d", cfg.samples);

    move_cursor(row++, 1);
    printf("Tdelay:  %d microseconds", cfg.tdelay);    

    row++;

    // Initialize memory graph if enabled
    if (cfg.showMemory) {
        memg.title_row = row;
        memg.graph_top = row + 1;
        memg.axis_col = axis_col;
        memg.point_left = point_left;
        memg.width = cfg.samples;
        memg.height = height;
        memg.point_char = '#';
        memg.y_max = 1.0;

         // Initial labels (updated dynamically later)
        snprintf(mem_top_label, sizeof(mem_top_label), "1 GB");
        snprintf(mem_bot_label, sizeof(mem_bot_label), "0 GB");

        memg.unit_label_top = mem_top_label;
        memg.unit_label_bottom = mem_bot_label;

        move_cursor(memg.title_row, 1);
        printf(">>> Memory Utilization");
        draw_graph_frame(&memg);

        row = memg.graph_top + height + 2;
    }

     // Initialize CPU graph if enabled
    if (cfg.showCPU) {
        cpug.title_row = row;
        cpug.graph_top = row + 1;
        cpug.axis_col = axis_col;
        cpug.point_left = point_left;
        cpug.width = cfg.samples;
        cpug.height = height;
        cpug.point_char = ':';
        cpug.y_max = 100.0;
        cpug.unit_label_top = "100%";
        cpug.unit_label_bottom = "0%";

        move_cursor(cpug.title_row, 1);
        printf(">>> CPU Utilization");
        draw_graph_frame(&cpug);

        row = cpug.graph_top + height + 2;
    }

    // Initialize users section if enabled
    if (cfg.showUsers) {
        users_title_row = row;
        users_list_row = row + 1;

        move_cursor(users_title_row, 1);
        printf("### Sessions/users ###");

        row += 2;
    }

    prompt_row = row + 2;

    if (cfg.showMemory) {
        mem_pid = start_worker(&cfg, run_memory_worker, mem_pipe);
        if (mem_pid < 0) {
            fprintf(stderr, "Error: could not start memory worker\n");
            return EXIT_FAILURE;
        }
    }

    if (cfg.showCPU) {
        cpu_pid = start_worker(&cfg, run_cpu_worker, cpu_pipe);
        if (cpu_pid < 0) {
            fprintf(stderr, "Error: could not start cpu worker\n");
            stop_child(mem_pid);
            wait_child(mem_pid);
            close_pipe_read_end(mem_pipe);
            return EXIT_FAILURE;
        }
    }

    if (cfg.showUsers) {
        users_pid = start_worker(&cfg, run_users_worker, users_pipe);
        if (users_pid < 0) {
            fprintf(stderr, "Error: could not start users worker\n");
            stop_child(mem_pid);
            stop_child(cpu_pid);
            wait_child(mem_pid);
            wait_child(cpu_pid);
            close_pipe_read_end(mem_pipe);
            close_pipe_read_end(cpu_pipe);
            return EXIT_FAILURE;
        }
    }
    
    // Main sampling loop: read data from workers and update display
    for (s = 0; s < cfg.samples; s++) {
        int got_sigint = consume_pending_sigint(&sigint_set);
        if (got_sigint == -1) {
            fprintf(stderr, "Error: could not check SIGINT state\n");
            exit_status = EXIT_FAILURE;
            quit_now = 1;
            break;
        }

        if (got_sigint) {
            if (ask_to_quit(prompt_row)) {
                quit_now = 1;
                break;
            }
        }
        
        // Read memory data from worker process
        if (cfg.showMemory) {
            MemoryMessage msg;
            int r;

            r = read_message(mem_pipe[0], &msg, sizeof(msg));

            if (r == -1) {
                fprintf(stderr, "Error: failed to read memory data\n");
                exit_status = EXIT_FAILURE;
                quit_now = 1;
                break;
            }

            // Update memory graph scaling and plot current usage if valid            move_cursor(memg.title_row, 1);
            clear_to_eol();

            if (msg.ok) {
                int mem_max;

                mem_max = round_up_gb(msg.total_gb);
                if (mem_max <= 0) {
                    mem_max = 1;
                }

                memg.y_max = (double)mem_max;
                snprintf(mem_top_label, sizeof(mem_top_label), "%d GB", mem_max);
                snprintf(mem_bot_label, sizeof(mem_bot_label), "0 GB");
                memg.unit_label_top = mem_top_label;
                memg.unit_label_bottom = mem_bot_label;

                printf(">>> Memory Utilization  %.2f GB used", msg.used_gb);
                draw_graph_frame(&memg);
                plot_point(&memg, s, msg.used_gb);
            } else {
                fprintf(stderr, "Error: memory information unavailable\n");
                printf(">>> Memory Utilization (error)");
            }
        }

         // Read CPU usage data from worker process
        if (cfg.showCPU) {
            CpuMessage msg;
            int r;

            r = read_message(cpu_pipe[0], &msg, sizeof(msg));

            if (r == -1) {
                fprintf(stderr, "Error: failed to read cpu data\n");
                exit_status = EXIT_FAILURE;
                quit_now = 1;
                break;
            }

            // Plot CPU usage value if measurement succeeded
            move_cursor(cpug.title_row, 1);
            clear_to_eol();

            if (msg.ok) {
                printf(">>> CPU Utilization  %.2f %%", msg.usage_percent);
                plot_point(&cpug, s, msg.usage_percent);
            } else {
                fprintf(stderr, "Error: CPU information unavailable from /proc/stat\n");
                printf(">>> CPU Utilization (error reading /proc/stat)");
            }
        }

        // Read user session snapshot from worker process
        if (cfg.showUsers) {
            UsersMessage msg;
            int r;

            r = read_message(users_pipe[0], &msg, sizeof(msg));

            if (r == -1) {
                fprintf(stderr, "Error: failed to read users data\n");
                exit_status = EXIT_FAILURE;
                quit_now = 1;
                break;
            }

            // Clear previous output and display updated user list
            move_cursor(users_list_row, 1);
            clear_from_cursor_down();

            if (msg.ok) {
                printf("%s", msg.text);
            } else {
                fprintf(stderr, "Error: user session information unavailable\n");
                printf("Error: could not read users\n");
            }

            printf("------------------------------\n");
        }
    }

     // If exiting early or error occurred, terminate all worker processes
    if (quit_now || exit_status == EXIT_FAILURE) {
        stop_child(mem_pid);
        stop_child(cpu_pid);
        stop_child(users_pid);
    }

    // Close all pipe read ends and wait for child processes to exit
    close_pipe_read_end(mem_pipe);
    close_pipe_read_end(cpu_pipe);
    close_pipe_read_end(users_pipe);

    wait_child(mem_pid);
    wait_child(cpu_pid);
    wait_child(users_pid);

    // Move cursor below output before program exit
    move_cursor(prompt_row + 2, 1);
    printf("\n");

    return exit_status;
}