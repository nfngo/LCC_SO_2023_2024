#include "../include/task.h"
#include "../include/utils.h"

int init_queue(Tasks_queue *queue)
{
    queue->max_capacity = QUEUE_MAX_SIZE;
    queue->current_size = 0;
    queue->front = queue->rear = NULL;
    return 0;
}

int is_empty(Tasks_queue *queue)
{
    return (queue->front == NULL && queue->current_size == 0);
}

int create_task(Task *task, int task_id, int client_id, int estimated_time, long long arrival_time, int flag, char *args)
{
    Task *new_task = malloc(sizeof(Task));
    if (new_task == NULL)
    {
        printf("Error while creating new task\n");
        return -1;
    }
    new_task->task_id = task_id;
    new_task->client_id = client_id;
    new_task->estimated_time = estimated_time;
    new_task->arrival_time = arrival_time;
    new_task->flag = flag;
    new_task->cmds = malloc(CMDS_ARGS_MAX_SIZE * sizeof(char *));
    new_task->args = malloc(CMDS_ARGS_MAX_SIZE * sizeof(char *));

    // -u
    if (flag == 0)
    {
        split_commands_from_args(args, new_task->cmds, new_task->args, 0);
        new_task->number_of_cmds = 1;
    }
    // -p
    else if (flag == 1)
    {
        int number_of_cmds = split_commands_with_pipes(args, new_task->cmds, new_task->args);
        new_task->number_of_cmds = number_of_cmds;
    }
    new_task->burst_time = 0;
    new_task->end_time = 0;
    new_task->status = SCHEDULED;
    new_task->next_task = NULL;

    return 0;
}

int add_task_to_queue_FCFS(Tasks_queue *queue, int task_id, int client_id, int estimated_time, long long arrival_time, int flag, char *args)
{
    if (queue->current_size == queue->max_capacity)
    {
        perror("Queue is full\n");
        return -1;
    }
    Task *new_task = malloc(sizeof(Task));
    if (new_task == NULL)
    {
        perror("Error while creating new task\n");
        return -1;
    }
    else
    {
        new_task->task_id = task_id;
        new_task->client_id = client_id;
        new_task->estimated_time = estimated_time;
        new_task->arrival_time = arrival_time;
        new_task->flag = flag;
        new_task->cmds = malloc(CMDS_ARGS_MAX_SIZE * sizeof(char *));
        new_task->args = malloc(CMDS_ARGS_MAX_SIZE * sizeof(char *));

        // -u
        if (flag == 0)
        {
            split_commands_from_args(args, new_task->cmds, new_task->args, 0);
            new_task->number_of_cmds = 1;
        }
        // -p
        else if (flag == 1)
        {
            int number_of_cmds = split_commands_with_pipes(args, new_task->cmds, new_task->args);
            new_task->number_of_cmds = number_of_cmds;
        }
        new_task->burst_time = 0;
        new_task->end_time = 0;
        new_task->status = SCHEDULED;
        new_task->next_task = NULL;

        if (queue->front == NULL)
        {
            queue->front = new_task;
            queue->rear = new_task;
            queue->front->next_task = NULL;
            queue->rear->next_task = NULL;
        }
        else
        {
            queue->rear->next_task = new_task;
            queue->rear = new_task;
            queue->rear->next_task = NULL;
        }
        queue->current_size += 1;
    }
    return 0;
}

int add_task_to_queue_SJF(Tasks_queue *queue, int task_id, int client_id, int estimated_time, long long arrival_time, int flag, char *args)
{
    if (queue->current_size == queue->max_capacity)
    {
        perror("Queue is full\n");
        return -1;
    }
    Task *new_task = malloc(sizeof(Task));
    if (new_task == NULL)
    {
        perror("Error while creating new task\n");
        return -1;
    }
    else
    {
        new_task->task_id = task_id;
        new_task->client_id = client_id;
        new_task->estimated_time = estimated_time;
        new_task->arrival_time = arrival_time;
        new_task->flag = flag;
        new_task->cmds = malloc(CMDS_ARGS_MAX_SIZE * sizeof(char *));
        new_task->args = malloc(CMDS_ARGS_MAX_SIZE * sizeof(char *));

        // -u
        if (flag == 0)
        {
            split_commands_from_args(args, new_task->cmds, new_task->args, 0);
            new_task->number_of_cmds = 1;
        }
        // -p
        else if (flag == 1)
        {
            int number_of_cmds = split_commands_with_pipes(args, new_task->cmds, new_task->args);
            new_task->number_of_cmds = number_of_cmds;
        }
        new_task->burst_time = 0;
        new_task->end_time = 0;
        new_task->status = SCHEDULED;
        new_task->next_task = NULL;

        if (queue->front == NULL)
        {
            queue->front = new_task;
            queue->rear = new_task;
            queue->front->next_task = NULL;
            queue->rear->next_task = NULL;
        }
        else
        {
            Task *current;

            if (queue->front == NULL || (queue->front)->estimated_time > new_task->estimated_time)
            {
                new_task->next_task = queue->front;
                queue->front = new_task;
            }
            else
            {
                current = queue->front;
                while (current->next_task != NULL && current->next_task->estimated_time < new_task->estimated_time)
                {
                    current = current->next_task;
                }
                new_task->next_task = current->next_task;
                current->next_task = new_task;
            }
        }
        queue->current_size += 1;
    }
    return 0;
}

Task *remove_completed_task(Tasks_queue *queue, int task_id)
{
    Task *front = queue->front;

    if (!front)
        return front;

    if (front->task_id == task_id)
    {
        Task *tmp = front;
        front = front->next_task;
        free(tmp);
        queue->current_size = queue->current_size - 1;
        return front;
    }

    Task *current = front, *prev = NULL;
    while (current)
    {
        if (current->task_id == task_id)
        {
            prev->next_task = current->next_task;
            free(current->cmds);
            free(current->args);
            free(current);
            queue->current_size = queue->current_size - 1;
            break;
        }
        prev = current;
        current = current->next_task;
    }
    return front;
}

void split_task_args(Task *task, char **exec_args, int index)
{
    char *string, *cmd;
    int j = 0;
    cmd = strdup(task->args[index]);

    while ((string = strsep(&cmd, " ")) != NULL)
    {
        exec_args[j] = strdup(string);
        j++;
    }
    exec_args[j] = NULL;

    free(cmd);
    free(string);
}