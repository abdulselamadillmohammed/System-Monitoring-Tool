#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <ctype.h>
#include <string.h>

#include "parser.h"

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
