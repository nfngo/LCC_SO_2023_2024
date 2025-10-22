#include "../include/utils.h"

char *trim_white_space(char *str)
{
    char *end;

    // Trim leading space
    while (isspace((unsigned char)*str))
        str++;

    if (*str == 0)
        return str;

    // Trim trailing space
    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end))
        end--;

    end[1] = '\0';

    return str;
}

int split_commands_from_args(char *req_args, char **cmds, char **args, int index)
{
    char *string;

    char *info = malloc(strlen(req_args) + 1);
    if (info == NULL)
    {
        perror("Error allocating memory\n");
        return -1;
    }
    strcpy(info, req_args);

    string = strsep(&info, " ");
    cmds[index] = strdup(string);
    args[index] = strdup(req_args);

    free(string);

    return 0;
}

int split_commands_with_pipes(char *req_args, char **cmds, char **args)
{
    int i = 0;
    char *string;

    char **temp = malloc(CMDS_ARGS_MAX_SIZE * sizeof(char *));

    char *info = malloc(strlen(req_args) + 1);
    if (info == NULL)
    {
        perror("Error allocating memory\n");
        return -1;
    }
    strcpy(info, req_args);

    // split by pipes
    while ((string = strsep(&info, "|")) != NULL)
    {
        temp[i] = string;
        i++;
    }
    temp[i] = NULL;

    int j = 0;
    while (temp[j] != NULL)
    {
        // remove white spaces
        temp[j] = trim_white_space(temp[j]);
        // split each command
        split_commands_from_args(temp[j], cmds, args, j);
        j++;
    }
    free(info);
    free(string);
    free(temp);
    return j;
}

long long get_current_time_of_day()
{
    struct timeval te;
    gettimeofday(&te, NULL);

    long long milliseconds = te.tv_sec * 1000LL + te.tv_usec / 1000;

    return milliseconds;
}