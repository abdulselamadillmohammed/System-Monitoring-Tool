// parser.h

#ifndef PARSER_H
#define PARSER_H

#include "monitor.h"

int is_number_string(char *s);
int parse_args(int argc, char **argv, Config *cfg);

#endif