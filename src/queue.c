#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include "io_request.h"

/* Kuyruk dugumu: oncelik sirasina gore bagli liste */
typedef struct Node {
    IORequest *req;
    struct Node *next;
} Node;

static Node *head = NULL;
static pthread_mutex_t q_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  q_not_empty = PTHREAD_COND_INITIALIZER;

void queue_init(void) {
    head = NULL;
}

/* Istegi onceligine gore dogru yere ekler.
   Ayni oncelikte olanlar gelis sirasini korur (FIFO). */
void queue_push(IORequest *r) {
    Node *n = malloc(sizeof(Node));
    if (!n) { perror("malloc"); exit(1); }
    n->req = r;
    n->next = NULL;

    pthread_mutex_lock(&q_mutex);           /* kritik bolge basi */

    if (head == NULL || r->priority < head->req->priority) {
        n->next = head;
        head = n;
    } else {
        Node *cur = head;
        while (cur->next && cur->next->req->priority <= r->priority)
            cur = cur->next;
        n->next = cur->next;
        cur->next = n;
    }

    pthread_cond_signal(&q_not_empty);      /* bekleyen worker'i uyandir */
    pthread_mutex_unlock(&q_mutex);         /* kritik bolge sonu */
}

/* En yuksek oncelikli istegi cikarir. Kuyruk bossa dolana kadar bekler. */
IORequest *queue_pop(void) {
    pthread_mutex_lock(&q_mutex);

    while (head == NULL)
        pthread_cond_wait(&q_not_empty, &q_mutex);

    Node *n = head;
    head = n->next;

    pthread_mutex_unlock(&q_mutex);

    IORequest *r = n->req;
    free(n);
    return r;
}
