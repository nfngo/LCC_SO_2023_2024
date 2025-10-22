#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define QUEUE_MAX_SIZE 20
#define CMDS_ARGS_MAX_SIZE 20
#define BUFFER_MAX_SIZE 1024

// Task status
#define COMPLETED 1
#define SCHEDULED -1
#define WAITING_TO_EXECUTE 2
#define EXECUTING 0

// Error messages
#define CHILD_PROCESS_ERROR "Error while creating child process\n"
#define PIPE_ERROR "Error while creating pipe\n"
#define OPEN_FILE_ERROR "Error while opening file\n"
#define CLOSE_FILE_ERROR "Error while closing file\n"

typedef struct task
{
    int client_id;
    int task_id;
    int estimated_time;
    long long arrival_time;
    long long burst_time;
    long long end_time;
    // 0 - "-u"
    // 1 - "-p"
    int flag;
    int number_of_cmds;
    char **cmds;
    char **args;
    int status;
    struct task *next_task;
} Task;

typedef struct task_queue
{
    int max_capacity, current_size;
    struct task *front, *rear;
} Tasks_queue;

int init_queue(Tasks_queue *queue);
int is_empty(Tasks_queue *queue);
int add_task_to_queue_FCFS(Tasks_queue *queue, int task_id, int client_id, int estimated_time, long long arrival_time, int flag, char *args);
int add_task_to_queue_SJF(Tasks_queue *queue, int task_id, int client_id, int estimated_time, long long arrival_time, int flag, char *args);
void split_task_args(Task *task, char **exec_args, int index);
Task *remove_completed_task(Tasks_queue *queue, int task_id);