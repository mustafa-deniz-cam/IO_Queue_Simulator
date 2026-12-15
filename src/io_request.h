#ifndef IO_REQUEST_H
#define IO_REQUEST_H

#include <time.h>

#define NUM_REQUESTS 8

typedef enum { READ, WRITE } ReqType;

typedef struct {
    int id;
    ReqType type;
    int priority;      /* 1 = en yuksek oncelik */
    int sector;        /* simule disk adresi */
    int service_ms;    /* islem suresi (ms) */
    struct timespec arrival, start, finish;
} IORequest;

/* queue.c - Mustafa */
void queue_init(void);
void queue_push(IORequest *r);
IORequest *queue_pop(void);

/* client.c - Mustafa */
void *client_thread(void *arg);

/* worker.c - arkadas */
void *worker_thread(void *arg);

#endif