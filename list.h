#ifndef LIST_H
#define LIST_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

struct node;

// Generic reference node used for room members and DM lists
struct user_ref {
    struct node *user;
    struct user_ref *next;
};

// User node
struct node {
    char username[30];
    int socket;
    struct user_ref *dm_list;
    struct node *next;
};

// Room node
struct room {
    char name[30];
    struct user_ref *members;
    struct room *next;
};

/////////////////// USERLIST //////////////////////////
struct node* insertFirstU(struct node *head, int socket, char *username);
struct node* findU(struct node *head, char *username);
struct node* findUBySocket(struct node *head, int socket);
struct node* removeU(struct node *head, int socket);

/////////////////// ROOMLIST //////////////////////////
struct room* createRoom(struct room *head, char *roomname);
struct room* findRoom(struct room *head, char *roomname);
bool addUserToRoom(struct room *r, struct node *user);
bool removeUserFromRoom(struct room *r, struct node *user);
void removeUserFromAllRooms(struct room *room_head, struct node *user);
bool isUserInRoom(struct room *r, struct node *user);

/////////////////// DIRECT MESSAGES ///////////////////
bool addDM(struct node *u1, struct node *u2);
bool removeDM(struct node *u1, struct node *u2);
void removeUserFromAllDMs(struct node *user_head, struct node *user);
bool areUsersConnected(struct node *u1, struct node *u2, struct room *room_head);

/////////////////// CLEANUP ///////////////////////////
void freeAllUsers(struct node *head);
void freeAllRooms(struct room *head);

#endif