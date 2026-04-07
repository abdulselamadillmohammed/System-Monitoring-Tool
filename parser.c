// parser.c

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <ctype.h>
#include <string.h>

#include "parser.h"

// Returns 1 if string consists only of digits, 0 otherwise.
// Used to validate numeric command-line inputs.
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

// Parses command-line arguments and populates Config struct.
// Supports both positional arguments (samples, tdelay) and flags.
// Returns 0 on success, -1 on error.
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

        // Enable memory display
        else if (strcmp(argv[i], "--memory") == 0) { 
            flag_seen = 1;
            cfg->showMemory = 1;
        }

        // Enable CPU display
        else if (strcmp(argv[i], "--cpu") == 0) {
            flag_seen = 1;
            cfg->showCPU = 1;
        }

        // Enable users display
        else if (strcmp(argv[i], "--users") == 0) {
            flag_seen = 1;
            cfg->showUsers = 1;
        }
        
        // Handle positional arguments (samples, tdelay)
        else if (is_number_string(argv[i])) {

            // Positional arguments must appear before flags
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

        // Invalid argument case
        else {
            fprintf(stderr, "Error: %s is an invalid argument\n", argv[i]);
            return -1;
        }
    }

    // Default: enable all displays if none specified
    if (!cfg->showMemory && !cfg->showCPU && !cfg->showUsers) {
        cfg->showMemory = 1;
        cfg->showCPU = 1;
        cfg->showUsers = 1;
    }

    return 0;
}