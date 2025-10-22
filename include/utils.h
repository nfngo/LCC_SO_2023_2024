#include "../include/client_request.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <sys/time.h>

#define CMDS_ARGS_MAX_SIZE 20

char *trim_white_space(char *str);
int split_commands_from_args(char *req_args, char **cmds, char **args, int index);
int split_commands_with_pipes(char *req_args, char **cmds, char **args);
long long get_current_time_of_day();