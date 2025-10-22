#define SERVER "../tmp/fifo_server"
#define CLIENT "../tmp/fifo_client"

typedef struct client_request
{
    int client_id;
    int time;
    // 0 - "-u"
    // 1 - "-p"
    int flag;
    char args[300];
    // 0 - execute
    // 1 - status
    // 2 - child response
    // 3 - exit
    int option;
} Client_request;