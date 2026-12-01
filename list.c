#include "list.h"

/////////////////// USERLIST //////////////////////////

struct node* insertFirstU(struct node *head, int socket, char *username) {
    if (findU(head, username) == NULL) {
        struct node *link = (struct node*) malloc(sizeof(struct node));
        link->socket = socket;
        strncpy(link->username, username, sizeof(link->username) - 1);
        link->username[sizeof(link->username) - 1] = '\0';
        link->dm_list = NULL;
        link->next = head;
        head = link;
    } else {
        printf("Duplicate: %s\n", username);
    }
    return head;
}

struct node* findU(struct node *head, char *username) {
    struct node *current = head;
    while (current != NULL) {
        if (strcmp(current->username, username) == 0) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

struct node* findUBySocket(struct node *head, int socket) {
    struct node *current = head;
    while (current != NULL) {
        if (current->socket == socket) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

struct node* removeU(struct node *head, int socket) {
    struct node *curr = head;
    struct node *prev = NULL;

    while (curr != NULL) {
        if (curr->socket == socket) {
            if (prev == NULL) {
                head = curr->next;
            } else {
                prev->next = curr->next;
            }
            // Free this user's dm_list
            struct user_ref *dm = curr->dm_list;
            while (dm != NULL) {
                struct user_ref *tmp = dm;
                dm = dm->next;
                free(tmp);
            }
            free(curr);
            return head;
        }
        prev = curr;
        curr = curr->next;
    }
    return head;
}

/////////////////// ROOMLIST //////////////////////////

struct room* createRoom(struct room *head, char *roomname) {
    if (findRoom(head, roomname) != NULL) {
        return head; // Room already exists
    }
    struct room *new_room = (struct room*) malloc(sizeof(struct room));
    strncpy(new_room->name, roomname, sizeof(new_room->name) - 1);
    new_room->name[sizeof(new_room->name) - 1] = '\0';
    new_room->members = NULL;
    new_room->next = head;
    return new_room;
}

struct room* findRoom(struct room *head, char *roomname) {
    struct room *curr = head;
    while (curr != NULL) {
        if (strcmp(curr->name, roomname) == 0) {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

bool isUserInRoom(struct room *r, struct node *user) {
    if (r == NULL || user == NULL) return false;
    struct user_ref *curr = r->members;
    while (curr != NULL) {
        if (curr->user == user) {
            return true;
        }
        curr = curr->next;
    }
    return false;
}

bool addUserToRoom(struct room *r, struct node *user) {
    if (r == NULL || user == NULL) return false;
    if (isUserInRoom(r, user)) return false;

    struct user_ref *ref = (struct user_ref*) malloc(sizeof(struct user_ref));
    ref->user = user;
    ref->next = r->members;
    r->members = ref;
    return true;
}

bool removeUserFromRoom(struct room *r, struct node *user) {
    if (r == NULL || user == NULL) return false;
    struct user_ref *curr = r->members;
    struct user_ref *prev = NULL;

    while (curr != NULL) {
        if (curr->user == user) {
            if (prev == NULL) {
                r->members = curr->next;
            } else {
                prev->next = curr->next;
            }
            free(curr);
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

void removeUserFromAllRooms(struct room *room_head, struct node *user) {
    struct room *r = room_head;
    while (r != NULL) {
        removeUserFromRoom(r, user);
        r = r->next;
    }
}

/////////////////// DIRECT MESSAGES ///////////////////

static bool addRef(struct user_ref **list_head, struct node *target) {
    struct user_ref *curr = *list_head;
    while (curr != NULL) {
        if (curr->user == target) return false;
        curr = curr->next;
    }
    struct user_ref *ref = (struct user_ref*) malloc(sizeof(struct user_ref));
    ref->user = target;
    ref->next = *list_head;
    *list_head = ref;
    return true;
}

static bool removeRef(struct user_ref **list_head, struct node *target) {
    struct user_ref *curr = *list_head;
    struct user_ref *prev = NULL;
    while (curr != NULL) {
        if (curr->user == target) {
            if (prev == NULL) {
                *list_head = curr->next;
            } else {
                prev->next = curr->next;
            }
            free(curr);
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

bool addDM(struct node *u1, struct node *u2) {
    if (u1 == NULL || u2 == NULL || u1 == u2) return false;
    bool a = addRef(&u1->dm_list, u2);
    bool b = addRef(&u2->dm_list, u1);
    return a || b;
}

bool removeDM(struct node *u1, struct node *u2) {
    if (u1 == NULL || u2 == NULL) return false;
    bool a = removeRef(&u1->dm_list, u2);
    bool b = removeRef(&u2->dm_list, u1);
    return a || b;
}

void removeUserFromAllDMs(struct node *user_head, struct node *user) {
    struct node *curr = user_head;
    while (curr != NULL) {
        if (curr != user) {
            removeRef(&curr->dm_list, user);
        }
        curr = curr->next;
    }
}

bool areUsersConnected(struct node *u1, struct node *u2, struct room *room_head) {
    if (u1 == NULL || u2 == NULL || u1 == u2) return false;

    // Check DMs
    struct user_ref *dm = u1->dm_list;
    while (dm != NULL) {
        if (dm->user == u2) return true;
        dm = dm->next;
    }

    // Check shared rooms
    struct room *r = room_head;
    while (r != NULL) {
        if (isUserInRoom(r, u1) && isUserInRoom(r, u2)) {
            return true;
        }
        r = r->next;
    }
    return false;
}

/////////////////// CLEANUP ///////////////////////////

void freeAllUsers(struct node *head) {
    while (head != NULL) {
        struct node *tmp = head;
        head = head->next;

        struct user_ref *dm = tmp->dm_list;
        while (dm != NULL) {
            struct user_ref *dm_tmp = dm;
            dm = dm->next;
            free(dm_tmp);
        }
        free(tmp);
    }
}

void freeAllRooms(struct room *head) {
    while (head != NULL) {
        struct room *tmp = head;
        head = head->next;

        struct user_ref *m = tmp->members;
        while (m != NULL) {
            struct user_ref *m_tmp = m;
            m = m->next;
            free(m_tmp);
        }
        free(tmp);
    }
}