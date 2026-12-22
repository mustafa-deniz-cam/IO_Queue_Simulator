#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <time.h>
#include "io_request.h"

/* Her client thread bir G/C istegini temsil eder:
   varis zamanini kaydeder ve istegi ortak kuyruga ekler. */
void *client_thread(void *arg) {
    IORequest *r = (IORequest *)arg;

    clock_gettime(CLOCK_MONOTONIC, &r->arrival);
    printf("[CLIENT] Istek #%d kuyruga eklendi | %-5s | oncelik %d | sektor %4d\n",
           r->id, r->type == READ ? "READ" : "WRITE", r->priority, r->sector);
    fflush(stdout);

    queue_push(r);
    return NULL;
}
