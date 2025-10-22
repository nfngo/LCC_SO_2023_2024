#include "../include/client_request.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>

int main(int argc, char *argv[])
{

    if (argc < 2 || argc > 5)
    {
        printf("Usage:\n");
        printf("Execute task: ./client execute [time] [flag] [program_name args]\n");
        printf("Check tasks being executed: ./client status\n");
        return 1;
    }

    int server_fifo = open(SERVER, O_WRONLY);
    if (server_fifo == -1)
    {
        perror("Error while opening server FIFO\n");
        return -1;
    }

    char client_fifo_name[30];
    sprintf(client_fifo_name, "%s_%d", CLIENT, getpid());

    int client_fifo = mkfifo(client_fifo_name, 0666);
    if (client_fifo == -1)
    {
        perror("Error while creating client FIFO\n");
        return -1;
    }

    Client_request req;
    req.client_id = getpid();
    if (strcmp(argv[1], "execute") == 0)
    {
        req.option = 0;
        req.time = atoi(argv[2]);

        if (strcmp(argv[3], "-u") == 0)
        {
            req.flag = 0;
        }
        else if (strcmp(argv[3], "-p") == 0)
        {
            req.flag = 1;
        }
        else
        {
            write(1, "Enter a valid flag\n", 20);
            close(client_fifo);
            unlink(client_fifo_name);
            return -1;
        }
        strcpy(req.args, argv[4]);

        // write to server and close server fifo
        size_t wb_to_server = write(server_fifo, &req, sizeof(Client_request));
        if (wb_to_server == -1)
        {
            perror("Error while sending request to server\n");
            return -1;
        }
        close(server_fifo);

        // open client fifo and read message from servert
        int client_fifo = open(client_fifo_name, O_RDONLY);
        if (client_fifo == -1)
        {
            perror("Error while opening client FIFO\n");
            return -1;
        }

        char server_res[1024];
        size_t read_bytes = read(client_fifo, &server_res, 1024);
        if (read_bytes == -1)
        {
            perror("Error while reading server response\n");
            return -1;
        }

        // write to output
        size_t server_res_size = strlen(server_res);
        size_t written_bytes_to_output = write(1, server_res, server_res_size);
        if (written_bytes_to_output == -1)
        {
            perror("Error while writing response from server\n");
            return -1;
        }

        close(client_fifo);

        unlink(client_fifo_name);
    }
    else if (strcmp(argv[1], "status") == 0)
    {
        req.option = 1;
        // write to server and close server fifo
        ssize_t wb_to_server = write(server_fifo, &req, sizeof(Client_request));
        if (wb_to_server == -1)
        {
            perror("Error while sending request to server\n");
            return -1;
        }
        close(server_fifo);

        // open client fifo and read message from servert
        int client_fifo = open(client_fifo_name, O_RDONLY);
        if (client_fifo == -1)
        {
            perror("Error while opening client FIFO\n");
            return -1;
        }

        char server_res[1024];
        size_t read_bytes;
        while ((read_bytes = read(client_fifo, &server_res, 1024)) > 0)
        {
            // write to output
            size_t written_bytes_to_output = write(1, server_res, read_bytes);
            if (written_bytes_to_output == -1)
            {
                perror("Error while writing response from server\n");
                return -1;
            }
        };

        close(client_fifo);

        unlink(client_fifo_name);
    }

    else if (strcmp(argv[1], "exit") == 0)
    {
        req.option = 3;
        // write to server and close server fifo
        ssize_t wb_to_server = write(server_fifo, &req, sizeof(Client_request));
        if (wb_to_server == -1)
        {
            perror("Error while sending request to server\n");
            return -1;
        }
        close(server_fifo);
        close(client_fifo);

        unlink(client_fifo_name);
    }
    return 0;
}
