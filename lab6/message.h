#ifndef MESSAGE_H
#define MESSAGE_H

#define SEM_KEY 4661
#define SHM_KEY 4662
#define PERMS 0666
#define MAX_TEXT 256

typedef enum {
    MSG_KIND_EMPTY,
    MSG_KIND_STRING,
    MSG_KIND_FINISH
} msg_kind_t;

typedef struct {
    msg_kind_t kind;
    char text[MAX_TEXT];
} msg_t;

#endif
