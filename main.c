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

int main(int argc, char **argv){

    return 0;
}