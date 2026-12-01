#include "server.h"

int chat_serv_sock_fd; // server socket

/////////////////////////////////////////////
// USE THESE LOCKS AND COUNTER TO SYNCHRONIZE

int numReaders = 0; // keep count of the number of readers

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;   // mutex lock
pthread_mutex_t rw_lock = PTHREAD_MUTEX_INITIALIZER; // read/write lock

/////////////////////////////////////////////

char const *server_MOTD = "Thanks for connecting to the BisonChat Server.\n\nchat>";

struct node *head = NULL;
struct room *room_head = NULL;

void start_read() {
    pthread_mutex_lock(&mutex);
    numReaders++;
    if (numReaders == 1) {
        pthread_mutex_lock(&rw_lock);
    }
    pthread_mutex_unlock(&mutex);
}

void end_read() {
    pthread_mutex_lock(&mutex);
    numReaders--;
    if (numReaders == 0) {
        pthread_mutex_unlock(&rw_lock);
    }
    pthread_mutex_unlock(&mutex);
}

void start_write() {
    pthread_mutex_lock(&rw_lock);
}

void end_write() {
    pthread_mutex_unlock(&rw_lock);
}

int main(int argc, char **argv) {
    signal(SIGINT, sigintHandler);

    // Create the default room for all clients to join when initially connecting
    start_write();
    room_head = createRoom(room_head, DEFAULT_ROOM);
    end_write();

    // Open server socket
    chat_serv_sock_fd = get_server_socket();

    // Get ready to accept connections
    if (start_server(chat_serv_sock_fd, BACKLOG) == -1) {
        printf("start server error\n");
        exit(1);
    }

    printf("Server Launched! Listening on PORT: %d\n", PORT);

    // Main execution loop
    while (1) {
        int new_client = accept_client(chat_serv_sock_fd);
        if (new_client != -1) {
            int *client_sock = (int *) malloc(sizeof(int));
            *client_sock = new_client;
            pthread_t new_client_thread;
            pthread_create(&new_client_thread, NULL, client_receive, (void *)client_sock);
            pthread_detach(new_client_thread);
        }
    }

    close(chat_serv_sock_fd);
    return 0;
}

int get_server_socket() {
    int opt = TRUE;
    int master_socket;
    struct sockaddr_in address;

    if ((master_socket = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    if (setsockopt(master_socket, SOL_SOCKET, SO_REUSEADDR, (char *)&opt, sizeof(opt)) < 0) {
        perror("setsockopt");
        exit(EXIT_FAILURE);
    }

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(master_socket, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }

    return master_socket;
}

int start_server(int serv_socket, int backlog) {
    int status = 0;
    if ((status = listen(serv_socket, backlog)) == -1) {
        printf("socket listen error\n");
    }
    return status;
}

int accept_client(int serv_sock) {
    int reply_sock_fd = -1;
    socklen_t sin_size = sizeof(struct sockaddr_storage);
    struct sockaddr_storage client_addr;

    if ((reply_sock_fd = accept(serv_sock, (struct sockaddr *)&client_addr, &sin_size)) == -1) {
        printf("socket accept error\n");
    }
    return reply_sock_fd;
}

/* Handle SIGINT (CTRL+C) */
void sigintHandler(int sig_num) {
    printf("\nError: Forced Exit.\n");
    printf("--------CLOSING ACTIVE USERS--------\n");

    start_write();

    // Notify and close all active client sockets
    struct node *curr = head;
    char *shutdown_msg = "\nServer is shutting down. Goodbye!\n";
    while (curr != NULL) {
        send(curr->socket, shutdown_msg, strlen(shutdown_msg), 0);
        close(curr->socket);
        curr = curr->next;
    }

    // Free all allocated memory
    freeAllRooms(room_head);
    room_head = NULL;
    freeAllUsers(head);
    head = NULL;

    end_write();

    close(chat_serv_sock_fd);
    exit(0);
}