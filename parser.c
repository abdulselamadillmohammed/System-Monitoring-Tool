// parser.c

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <ctype.h>
#include <string.h>

#include "parser.h"

// check if string contains only digits
int is_number_string(char *s){
    if (s == NULL || s[0] == '\0'){
        return 0;   
    }

    for (int i = 0; s[i] != '\0'; i++){
        if (!isdigit(s[i])){
            return 0;
        }         
    }

    return 1;
}

int parse_args(int argc, char **argv, Config *cfg) {
    int postional_count = 0;
    int flag_seen = 0;

    if (cfg == NULL) {
        fprintf(stderr, "Error: no config given\n");
        return -1;
    }

    for (int i = 1; i < argc; i++) {

        // --samples=
        if (strncmp(argv[i], "--samples=", 10) == 0) { 
            char *value = argv[i] + 10;
            flag_seen = 1;
            
            if (!is_number_string(value)) { 
                fprintf(stderr, "Error: %s is not valid input for samples\n", value);
                return -1;
            }

            cfg->samples = atoi(value);
        }

        // --tdelay= 
        else if (strncmp(argv[i], "--tdelay=", 9) == 0) { 
            char *value = argv[i] + 9;
            flag_seen = 1;

            if (!is_number_string(value)) {
                fprintf(stderr, "Error: %s is not valid input for tdelay", value);
                return -1;
            }

            cfg->tdelay = atoi(value);
        }

        else if (strcmp(argv[i], "--memory") == 0) { 
            flag_seen = 1;
            cfg->showMemory = 1;
        }

        else if (strcmp(argv[i], "--cpu") == 0) {
            flag_seen = 1;
            cfg->showCPU = 1;
        }

        else if (strcmp(argv[i], "--users") == 0) {
            flag_seen = 1;
            cfg->showUsers = 1;
        }
        
        // detect positonal arguments
        else if (is_number_string(argv[i])) {

            // checking that positional args came first
            if (flag_seen) {
                fprintf(stderr, "Error: positional arguments must come first\n");
                return -1;
            }

            int value = atoi(argv[i]);

            if (postional_count == 0) {
                cfg->samples = value;
            }
            else if (postional_count == 1){
                cfg->tdelay = value;
            }
            else {
                fprintf(stderr, "Error: too many positional arguments\n");
                return -1;
            }
            postional_count++;
        }

        // invalid argument
        else {
            fprintf(stderr, "Error: %s is an invalid argument\n", argv[i]);
            return -1;
        }
    }

    // default
    if (!cfg->showMemory && !cfg->showCPU && !cfg->showUsers) {
        cfg->showMemory = 1;
        cfg->showCPU = 1;
        cfg->showUsers = 1;
    }

    return 0;
}