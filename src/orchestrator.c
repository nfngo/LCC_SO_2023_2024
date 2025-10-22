#include "../include/utils.h"
#include "../include/task.h"
#include <string.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>

#define DEBUG 1

int print_status(Tasks_queue *queue, char *output_folder, int client_id, int server_fifo_write)
{
    char *scheduled_buffer = malloc(BUFFER_MAX_SIZE);
    memset(scheduled_buffer, 0, BUFFER_MAX_SIZE);

    char *executing_buffer = malloc(BUFFER_MAX_SIZE);
    memset(executing_buffer, 0, BUFFER_MAX_SIZE);

    snprintf(scheduled_buffer + strlen(scheduled_buffer), BUFFER_MAX_SIZE, "Scheduled\n");
    snprintf(executing_buffer + strlen(executing_buffer), BUFFER_MAX_SIZE, "Executing\n");

    // group tasks by status
    Task *task = queue->front;
    while (task)
    {
        if (task->flag == 0)
        {
            if (task->status == SCHEDULED)
            {
                snprintf(scheduled_buffer + strlen(scheduled_buffer), BUFFER_MAX_SIZE, "Task #%d: %s ", task->task_id, task->cmds[0]);
                snprintf(scheduled_buffer + strlen(scheduled_buffer), BUFFER_MAX_SIZE, "\n");
            }
            else if (task->status == EXECUTING)
            {
                snprintf(executing_buffer + strlen(executing_buffer), BUFFER_MAX_SIZE, "Task #%d: %s ", task->task_id, task->cmds[0]);
                snprintf(executing_buffer + strlen(executing_buffer), BUFFER_MAX_SIZE, "\n");
            }
        }
        else if (task->flag == 1)
        {
            int i;
            if (task->status == SCHEDULED)
            {
                snprintf(scheduled_buffer + strlen(scheduled_buffer), BUFFER_MAX_SIZE, "Task #%d: ", task->task_id);

                for (i = 0; i < task->number_of_cmds - 1; i++)
                {
                    snprintf(scheduled_buffer + strlen(scheduled_buffer), BUFFER_MAX_SIZE, "%s | ", task->cmds[i]);
                }
                snprintf(scheduled_buffer + strlen(scheduled_buffer), BUFFER_MAX_SIZE, "%s\n", task->cmds[i]);
            }
            else if (task->status == EXECUTING)
            {
                snprintf(executing_buffer + strlen(executing_buffer), BUFFER_MAX_SIZE, "Task #%d: ", task->task_id);

                for (i = 0; i < task->number_of_cmds - 1; i++)
                {
                    snprintf(executing_buffer + strlen(executing_buffer), BUFFER_MAX_SIZE, "%s | ", task->cmds[i]);
                }
                snprintf(executing_buffer + strlen(executing_buffer), BUFFER_MAX_SIZE, "%s\n", task->cmds[i]);
            }
        }
        task = task->next_task;
    }

    pid_t send_pid = fork();
    if (send_pid == -1)
    {
        perror(CHILD_PROCESS_ERROR);
        return -1;
    }
    if (send_pid == 0)
    {
        // open fifo to send response to client
        char client_fifo_name[30];
        sprintf(client_fifo_name, "%s_%d", CLIENT, client_id);

        int client_fifo = open(client_fifo_name, O_WRONLY);
        if (client_fifo == -1)
        {
            perror("Error while opening client FIFO\n");
            return -1;
        }

        int wr_sched = write(client_fifo, scheduled_buffer, strlen(scheduled_buffer));
        if (wr_sched == -1)
        {
            perror("Error while sending status to client\n");
            return -1;
        }

        int wr_exec = write(client_fifo, executing_buffer, strlen(executing_buffer));
        if (wr_exec == -1)
        {
            perror("Error while sending status to client\n");
            return -1;
        };

        write(client_fifo, "Completed\n", 11);

        // open file
        char log_file_path[60];
        sprintf(log_file_path, "%s/log.txt", output_folder);

        int log_file_fd = open(log_file_path, O_RDONLY, 0666);
        if (log_file_fd == -1)
        {
            perror(OPEN_FILE_ERROR);
            return -1;
        }

        char read_buffer[BUFFER_MAX_SIZE];
        ssize_t bytes_read;
        while ((bytes_read = read(log_file_fd, read_buffer, BUFFER_MAX_SIZE)) > 0)
        {
            write(client_fifo, &read_buffer, bytes_read);
        }

        close(log_file_fd);
        close(client_fifo);

        // SEND UNLOCK
        Client_request response;
        response.option = 4;
        response.client_id = 0;
        // Write to server and close server fifo
        ssize_t wb_to_server = write(server_fifo_write, &response, sizeof(Client_request));
        if (wb_to_server == -1)
        {
            perror("Error while sending request to server\n");
            return -1;
        }

        close(server_fifo_write);

        free(scheduled_buffer);
        free(executing_buffer);

        _exit(EXIT_SUCCESS);
    }

    free(scheduled_buffer);
    free(executing_buffer);

    return 0;
}

int execute_task_u(Task *task, char *output_folder, int server_fifo_write)
{
    if (DEBUG)
        printf("--- Task %d ---\n", task->task_id);

    int status;
    pid_t exec_pid = fork();

    if (exec_pid == -1)
    {
        perror(CHILD_PROCESS_ERROR);
        return -1;
    }

    if (exec_pid == 0)
    {
        char *exec_args[CMDS_ARGS_MAX_SIZE];
        split_task_args(task, exec_args, 0);

        if (DEBUG == 1)
        {
            int j = 0;
            while (exec_args[j] != NULL)
            {
                printf("-- Exec_args[%d]: %s\n", j, exec_args[j]);
                j++;
            }
        }

        char filename[100];
        sprintf(filename, "%s/task_%d.txt", output_folder, task->task_id);

        int out_fd = open(filename, O_CREAT | O_TRUNC | O_WRONLY, 0666);
        if (out_fd == -1)
        {
            perror(OPEN_FILE_ERROR);
            _exit(EXIT_FAILURE);
            return -1;
        }

        dup2(out_fd, 1);
        dup2(out_fd, 2);
        close(out_fd);

        int exec_res = execvp(task->cmds[0], exec_args);
        if (exec_res == -1)
        {
            char msg[50];
            sprintf(msg, "Error trying to run task %d\n", task->task_id);
            perror(msg);
            _exit(EXIT_FAILURE);
            return -1;
        }
        _exit(EXIT_SUCCESS);
    }

    wait(&status);

    task->end_time = get_current_time_of_day();
    task->burst_time = task->end_time - task->arrival_time;

    if (DEBUG)
    {
        printf("Executing time -U: %lld\n", task->burst_time);
        printf("---- End of Task %d ----\n", task->task_id);
    }

    // Create request to alert server that task is completed
    Client_request response;
    response.client_id = task->task_id;
    response.option = 2;
    response.time = task->burst_time;

    char *res_args_buff = malloc(300 * sizeof(char));
    memset(res_args_buff, 0, 300);
    snprintf(res_args_buff, 300, "Task #%d: %s %lld ms\n", task->task_id, task->cmds[0], task->burst_time);
    strcpy(response.args, res_args_buff);

    free(res_args_buff);

    // SEND CONFIRMATION
    // Write to server and close server fifo
    ssize_t wb_to_server = write(server_fifo_write, &response, sizeof(Client_request));
    if (wb_to_server == -1)
    {
        perror("Error while sending request to server\n");
        return -1;
    }
    close(server_fifo_write);

    return 0;
}

int execute_task_p(Task *task, char *output_folder, int server_fifo_write)
{
    int N = task->number_of_cmds;

    if (DEBUG)
    {
        printf("--- Task %d ---\n", task->task_id);
        printf("Number of commands to execute: %d\n", N);
    }

    int pipes[N - 1][2];

    int status;
    pid_t pid;

    char msg[50];
    sprintf(msg, "Error trying to run task %d\n", task->task_id);

    for (int i = 0; i < N; i++)
    {
        int res_pipe;

        char *exec_args[CMDS_ARGS_MAX_SIZE];
        split_task_args(task, exec_args, i);

        if (DEBUG)
        {
            int j = 0;
            while (exec_args[j] != NULL)
            {
                printf("-- Exec_args[%d]: %s\n", j, exec_args[j]);
                j++;
            }
        }

        if (i == 0)
        {
            res_pipe = pipe(pipes[i]);

            if (res_pipe == -1)
            {
                perror(PIPE_ERROR);
                _exit(EXIT_FAILURE);
                return -1;
            }

            pid = fork();
            if (pid == -1)
            {
                perror(CHILD_PROCESS_ERROR);
                _exit(EXIT_FAILURE);
                return -1;
            }

            if (pid == 0)
            {
                // close read
                close(pipes[i][0]);

                // output -> write pipe 0
                dup2(pipes[i][1], 1);

                // close write
                close(pipes[i][1]);

                int exec_res = execvp(task->cmds[i], exec_args);
                if (exec_res == -1)
                {
                    perror(msg);
                    _exit(EXIT_FAILURE);
                    return -1;
                }
                _exit(i);
            }
            else
            {
                close(pipes[i][1]);
            }
        }
        else if (i == N - 1)
        {

            pid = fork();
            if (pid == -1)
            {
                perror(CHILD_PROCESS_ERROR);
                _exit(EXIT_FAILURE);
                return -1;
            }

            if (pid == 0)
            {
                // close write
                close(pipes[i - 1][1]);

                // input -> read pipe N - 2
                dup2(pipes[i - 1][0], 0);

                // close read
                close(pipes[i - 1][0]);

                char filename[100];
                sprintf(filename, "%s/task_%d.txt", output_folder, task->task_id);

                int out_fd = open(filename, O_CREAT | O_TRUNC | O_WRONLY, 0666);
                if (out_fd == -1)
                {
                    perror(OPEN_FILE_ERROR);
                    _exit(EXIT_FAILURE);
                    return -1;
                }

                dup2(out_fd, 1);
                dup2(out_fd, 2);
                close(out_fd);

                int exec_res = execvp(task->cmds[i], exec_args);
                if (exec_res == -1)
                {
                    perror(msg);
                    _exit(EXIT_FAILURE);
                    return -1;
                }
                _exit(i);
            }
            else
            {
                // close read
                close(pipes[i - 1][0]);
            }
        }
        else
        {
            res_pipe = pipe(pipes[i]);

            if (res_pipe == -1)
            {
                perror(PIPE_ERROR);
                _exit(EXIT_FAILURE);
                return -1;
            }

            pid = fork();
            if (pid == -1)
            {
                perror(CHILD_PROCESS_ERROR);
                _exit(EXIT_FAILURE);
                return -1;
            }
            if (pid == 0)
            {
                close(pipes[i][0]);

                dup2(pipes[i - 1][0], 0);
                dup2(pipes[i][1], 1);

                close(pipes[i - 1][0]);
                close(pipes[i][1]);

                int exec_res = execvp(task->cmds[i], exec_args);
                if (exec_res == -1)
                {
                    perror(msg);
                    _exit(EXIT_FAILURE);
                    return -1;
                }
                _exit(i);
            }
            else
            {
                close(pipes[i - 1][0]);
                close(pipes[i][1]);
            }
        }
    }

    for (int k = 0; k < N; k++)
    {
        wait(&status);
    }

    task->end_time = get_current_time_of_day();
    task->burst_time = task->end_time - task->arrival_time;

    // Create request to alert server that task is complete
    Client_request response;
    response.client_id = task->task_id;
    response.option = 2;
    response.time = task->burst_time;

    memset(response.args, 0, 300);
    snprintf(response.args + strlen(response.args), 300, "Task #%d: ", task->task_id);

    int i;
    for (i = 0; i < task->number_of_cmds - 1; i++)
    {
        snprintf(response.args + strlen(response.args), 300, "%s | ", task->cmds[i]);
    }
    snprintf(response.args + strlen(response.args), 300, "%s ", task->cmds[i]);

    snprintf(response.args + strlen(response.args), 300, "%lld ms\n", task->burst_time);

    // SEND CONFIRMATION
    // write to server and close server fifo
    ssize_t wb_to_server = write(server_fifo_write, &response, sizeof(Client_request));
    if (wb_to_server == -1)
    {
        perror("Error while sending request to server\n");
        return -1;
    }
    close(server_fifo_write);

    if (DEBUG)
    {
        printf("EXECUTING TIME -P: %lld\n", task->burst_time);
        printf("--- End of Task %d ---\n", task->task_id);
    }

    return 0;
}

int execute_tasks(Tasks_queue *queue, char *output_folder, int server_fifo_write, int unlock)
{
    Task *task = queue->front;

    if (DEBUG)
        printf("ORCHESTRATOR: UNLOCK %d \n", unlock);

    if (task && unlock)
    {
        if (DEBUG)
            printf("ORCHESTRATOR: EXECUTING TASK %d...\n", task->task_id);
        if (task && task->status == SCHEDULED)
        {
            task->status = EXECUTING;

            pid_t task_pid = fork();
            if (task_pid == -1)
            {
                perror(CHILD_PROCESS_ERROR);
                return -1;
            }
            if (task_pid == 0)
            {
                // Execute task
                if (task->flag == 0)
                {
                    execute_task_u(task, output_folder, server_fifo_write);
                }
                else if (task->flag == 1)
                {
                    execute_task_p(task, output_folder, server_fifo_write);
                }
                _exit(EXIT_SUCCESS);
            }
        }
    }
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc != 4)
    {
        printf("Usage:\n");
        printf("Start orchestrator: ./orchestrator [output_folder] [parallel-tasks] [sched-policy]\n");
        return 1;
    }

    int taskCounter = 1;
    int unlock = 1;

    // Create output folder
    char output_folder[50];
    sprintf(output_folder, "../%s", argv[1]);

    int create_output_folder = mkdir(output_folder, 0777);
    if (create_output_folder == -1)
    {
        perror("Error while creating output folder\n");
        return -1;
    }

    int parallel_tasks = atoi(argv[2]);

    int sched_policy;
    if (strcmp("FCFS", argv[3]) == 0)
    {
        sched_policy = 0;
    }
    if (strcmp("SJF", argv[3]) == 0)
    {
        sched_policy = 1;
    }

    // Create log file
    char log_file[60];
    sprintf(log_file, "%s/log.txt", output_folder);

    int log_file_fd = open(log_file, O_CREAT | O_TRUNC | O_WRONLY, 0666);
    if (log_file_fd == -1)
    {
        perror(OPEN_FILE_ERROR);
        return -1;
    }
    if (close(log_file_fd) == -1)
    {
        perror(CLOSE_FILE_ERROR);
        return -1;
    };

    int create_server_fifo = mkfifo(SERVER, 0666);
    if (create_server_fifo == -1)
    {
        perror("Error while creating server FIFO\n");
        return -1;
    }

    Tasks_queue queue;
    init_queue(&queue);

    Client_request inc_request;
    ssize_t read_bytes;

    int server_fifo_read = open(SERVER, O_RDONLY);
    if (server_fifo_read == -1)
    {
        perror("Error while opening server FIFO to read\n");
        return -1;
    }

    int server_fifo_write = open(SERVER, O_WRONLY);
    if (server_fifo_write == -1)
    {
        perror("Error while opening server FIFO to write\n");
        return -1;
    }

    char client_fifo_name[30];

    while ((read_bytes = read(server_fifo_read, &inc_request, sizeof(Client_request))) > 0)
    {
        int client_fifo;
        ssize_t written_bytes;

        switch (inc_request.option)
        {
        case 0:
            // register time
            long long arrival_time = get_current_time_of_day();

            // add task to queue
            int add_task;
            if (sched_policy == 0)
            {
                add_task = add_task_to_queue_FCFS(&queue, taskCounter, inc_request.client_id, inc_request.time, arrival_time, inc_request.flag, inc_request.args);
            }
            if (sched_policy == 1)
            {
                add_task = add_task_to_queue_SJF(&queue, taskCounter, inc_request.client_id, inc_request.time, arrival_time, inc_request.flag, inc_request.args);
            }

            // open fifo to send response to client
            sprintf(client_fifo_name, "%s_%d", CLIENT, inc_request.client_id);

            client_fifo = open(client_fifo_name, O_WRONLY);
            if (client_fifo == -1)
            {
                perror("Error while opening client FIFO\n");
                return -1;
            }

            if (add_task == -1)
            {
                written_bytes = write(client_fifo, "Tasks queue is full. Try again in a few seconds\n", 49);
                if (written_bytes == -1)
                {
                    perror("Error while writing response to client\n");
                    return -1;
                }
                close(client_fifo);
            }
            else
            {
                if (DEBUG)
                    printf("ORCHESTRATOR: ADDED TASK %d\n", taskCounter);
                char msg[BUFFER_MAX_SIZE];
                memset(msg, 0, BUFFER_MAX_SIZE);
                sprintf(msg, "Task %d Received\n", taskCounter);

                written_bytes = write(client_fifo, &msg, BUFFER_MAX_SIZE);
                if (written_bytes == -1)
                {
                    perror("Error while writing response to client\n");
                    return -1;
                }
                close(client_fifo);
                taskCounter++;
            }
            break;
        case 1:
            unlock = 0;
            print_status(&queue, output_folder, inc_request.client_id, server_fifo_write);
            break;
        case 2:
            if (DEBUG)
                printf("ORCHESTRATOR - Info to save to file: %s", inc_request.args);

            queue.front = remove_completed_task(&queue, inc_request.client_id);

            // Write to log file
            char filename[60];
            sprintf(filename, "%s/log.txt", output_folder);

            char file_buff[BUFFER_MAX_SIZE];

            sprintf(file_buff, "%s", inc_request.args);

            int results_fd = open(filename, O_CREAT | O_APPEND | O_WRONLY, 0666);
            if (results_fd == -1)
            {
                perror(OPEN_FILE_ERROR);
                return -1;
            }

            ssize_t wr = write(results_fd, file_buff, strlen(file_buff));
            if (wr == -1)
            {
                perror("Error while writing to results file\n");
                return -1;
            }
            close(results_fd);

            break;

        case 3:
            write(1, "Closing...\n", 12);
            close(server_fifo_read);
            close(server_fifo_write);
            unlink(SERVER);
            return 1;
            break;

        case 4:
            unlock = 1;
            break;
        }

        if (DEBUG)
            printf("ORCHESTRATOR: current queue size: %d\n", queue.current_size);

        execute_tasks(&queue, output_folder, server_fifo_write, unlock);
    }

    close(server_fifo_read);
    close(server_fifo_write);
    unlink(SERVER);
    wait(NULL);

    return 0;
}