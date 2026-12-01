#include "server.h"

#define DEFAULT_ROOM "Lobby"

// USE THESE LOCKS AND COUNTER TO SYNCHRONIZE
extern int numReaders;
extern pthread_mutex_t rw_lock;
extern pthread_mutex_t mutex;

extern struct node *head;
extern struct room *room_head;

extern char const *server_MOTD;

char *trimwhitespace(char *str) {
    char *end;

    // Trim leading space
    while (isspace((unsigned char)*str)) str++;

    if (*str == 0) // All spaces?
        return str;

    // Trim trailing space
    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) end--;

    // Write new null terminator character
    end[1] = '\0';

    return str;
}

static void cleanup_client(int client) {
    start_write();
    struct node *user = findUBySocket(head, client);
    if (user != NULL) {
        removeUserFromAllRooms(room_head, user);
        removeUserFromAllDMs(head, user);
        head = removeU(head, client);
    }
    end_write();
    close(client);
}

void *client_receive(void *ptr) {
    int client = *(int *) ptr; // socket
    free(ptr);

    int received, i;
    char buffer[MAXBUFF], sbuffer[MAXBUFF];
    char tmpbuf[MAXBUFF];
    char cmd[MAXBUFF], username[30];
    char *arguments[80];

    struct node *currentUser;

    send(client, server_MOTD, strlen(server_MOTD), 0);

    // Creating the guest user name and adding to Lobby
    sprintf(username, "guest%d", client);
    start_write();
    head = insertFirstU(head, client, username);
    currentUser = findUBySocket(head, client);
    struct room *lobby = findRoom(room_head, DEFAULT_ROOM);
    if (lobby != NULL && currentUser != NULL) {
        addUserToRoom(lobby, currentUser);
    }
    end_write();

    while (1) {
        memset(buffer, 0, sizeof(buffer));
        if ((received = read(client, buffer, MAXBUFF - 1)) > 0) {
            buffer[received] = '\0';
            strcpy(cmd, buffer);
            strcpy(sbuffer, buffer);

            // 1. Tokenize the input
            arguments[0] = strtok(cmd, delimiters);
            if (arguments[0] == NULL) {
                sprintf(buffer, "\nchat>");
                send(client, buffer, strlen(buffer), 0);
                continue;
            }

            i = 0;
            while (arguments[i] != NULL) {
                arguments[++i] = strtok(NULL, delimiters);
                strcpy(arguments[i - 1], trimwhitespace(arguments[i - 1]));
            }

            // 2. Execute command
            if (strcmp(arguments[0], "create") == 0) {
                if (arguments[1] != NULL) {
                    printf("create room: %s\n", arguments[1]);
                    start_write();
                    room_head = createRoom(room_head, arguments[1]);
                    end_write();
                    sprintf(buffer, "Room '%s' created.\nchat>", arguments[1]);
                } else {
                    sprintf(buffer, "Usage: create <room>\nchat>");
                }
                send(client, buffer, strlen(buffer), 0);
            }
            else if (strcmp(arguments[0], "join") == 0) {
                if (arguments[1] != NULL) {
                    printf("join room: %s\n", arguments[1]);
                    start_write();
                    struct room *r = findRoom(room_head, arguments[1]);
                    struct node *u = findUBySocket(head, client);
                    if (r != NULL && u != NULL) {
                        addUserToRoom(r, u);
                        sprintf(buffer, "Joined room '%s'.\nchat>", arguments[1]);
                    } else {
                        sprintf(buffer, "Room '%s' not found.\nchat>", arguments[1]);
                    }
                    end_write();
                } else {
                    sprintf(buffer, "Usage: join <room>\nchat>");
                }
                send(client, buffer, strlen(buffer), 0);
            }
            else if (strcmp(arguments[0], "leave") == 0) {
                if (arguments[1] != NULL) {
                    printf("leave room: %s\n", arguments[1]);
                    start_write();
                    struct room *r = findRoom(room_head, arguments[1]);
                    struct node *u = findUBySocket(head, client);
                    if (r != NULL && u != NULL && removeUserFromRoom(r, u)) {
                        sprintf(buffer, "Left room '%s'.\nchat>", arguments[1]);
                    } else {
                        sprintf(buffer, "Not in room '%s' or room not found.\nchat>", arguments[1]);
                    }
                    end_write();
                } else {
                    sprintf(buffer, "Usage: leave <room>\nchat>");
                }
                send(client, buffer, strlen(buffer), 0);
            }
            else if (strcmp(arguments[0], "connect") == 0) {
                if (arguments[1] != NULL) {
                    printf("connect to user: %s\n", arguments[1]);
                    start_write();
                    struct node *u = findUBySocket(head, client);
                    struct node *target = findU(head, arguments[1]);
                    if (u != NULL && target != NULL && u != target) {
                        addDM(u, target);
                        sprintf(buffer, "Connected to '%s'.\nchat>", arguments[1]);
                    } else {
                        sprintf(buffer, "User '%s' not found.\nchat>", arguments[1]);
                    }
                    end_write();
                } else {
                    sprintf(buffer, "Usage: connect <user>\nchat>");
                }
                send(client, buffer, strlen(buffer), 0);
            }
            else if (strcmp(arguments[0], "disconnect") == 0) {
                if (arguments[1] != NULL) {
                    printf("disconnect from user: %s\n", arguments[1]);
                    start_write();
                    struct node *u = findUBySocket(head, client);
                    struct node *target = findU(head, arguments[1]);
                    if (u != NULL && target != NULL && removeDM(u, target)) {
                        sprintf(buffer, "Disconnected from '%s'.\nchat>", arguments[1]);
                    } else {
                        sprintf(buffer, "Not connected to '%s'.\nchat>", arguments[1]);
                    }
                    end_write();
                } else {
                    sprintf(buffer, "Usage: disconnect <user>\nchat>");
                }
                send(client, buffer, strlen(buffer), 0);
            }
            else if (strcmp(arguments[0], "rooms") == 0) {
                printf("List all the rooms\n");
                buffer[0] = '\0';
                start_read();
                struct room *r = room_head;
                while (r != NULL) {
                    strcat(buffer, r->name);
                    strcat(buffer, "\n");
                    r = r->next;
                }
                end_read();
                strcat(buffer, "\nchat>");
                send(client, buffer, strlen(buffer), 0);
            }
            else if (strcmp(arguments[0], "users") == 0) {
                printf("List all the users\n");
                buffer[0] = '\0';
                start_read();
                currentUser = head;
                while (currentUser != NULL) {
                    strcat(buffer, currentUser->username);
                    strcat(buffer, "\n");
                    currentUser = currentUser->next;
                }
                end_read();
                strcat(buffer, "\nchat>");
                send(client, buffer, strlen(buffer), 0);
            }
            else if (strcmp(arguments[0], "login") == 0) {
                if (arguments[1] != NULL) {
                    start_write();
                    if (findU(head, arguments[1]) != NULL) {
                        sprintf(buffer, "Username '%s' is already taken.\nchat>", arguments[1]);
                    } else {
                        struct node *u = findUBySocket(head, client);
                        if (u != NULL) {
                            strncpy(u->username, arguments[1], sizeof(u->username) - 1);
                            u->username[sizeof(u->username) - 1] = '\0';
                            sprintf(buffer, "Logged in as '%s'.\nchat>", u->username);
                        }
                    }
                    end_write();
                } else {
                    sprintf(buffer, "Usage: login <username>\nchat>");
                }
                send(client, buffer, strlen(buffer), 0);
            }
            else if (strcmp(arguments[0], "help") == 0) {
                sprintf(buffer, "login <username> - \"login with username\" \ncreate <room> - \"create a room\" \njoin <room> - \"join a room\" \nleave <room> - \"leave a room\" \nusers - \"list all users\" \nrooms -  \"list all rooms\" \nconnect <user> - \"connect to user\" \ndisconnect <user> - \"disconnect from user\" \nexit - \"exit chat\" \nchat>");
                send(client, buffer, strlen(buffer), 0);
            }
            else if (strcmp(arguments[0], "exit") == 0 || strcmp(arguments[0], "logout") == 0) {
                cleanup_client(client);
                return NULL;
            }
            else {
                // 3. Sending a message selectively to shared-room & DM users
                start_read();
                struct node *sender = findUBySocket(head, client);
                if (sender != NULL) {
                    sprintf(tmpbuf, "\n::%s> %s\nchat>", sender->username, trimwhitespace(sbuffer));
                    strcpy(sbuffer, tmpbuf);

                    currentUser = head;
                    while (currentUser != NULL) {
                        if (client != currentUser->socket && areUsersConnected(sender, currentUser, room_head)) {
                            send(currentUser->socket, sbuffer, strlen(sbuffer), 0);
                        }
                        currentUser = currentUser->next;
                    }
                }
                end_read();

                // Echo prompt back to sender
                sprintf(buffer, "\nchat>");
                send(client, buffer, strlen(buffer), 0);
            }
        } else {
            // Client disconnected abruptly
            cleanup_client(client);
            return NULL;
        }
    }
    return NULL;
}