/*
 * main.c - Programın giriş noktası
 * Sorumlu: Burak Nizam
 *
 * 1. Kuyruğu başlatır.
 * 2. NUM_REQUESTS adet G/Ç isteğini hazırlar (id, tür, öncelik, sektör, süre).
 * 3. Worker thread'i (disk) ve her istek için bir client thread'i başlatır.
 *    Client'lar 30 ms arayla başlatılır; böylece worker meşgulken kuyrukta
 *    birden fazla istek birikir ve öncelik sıralaması gözlemlenebilir.
 * 4. Tüm thread'ler bitince her isteğin bekleme ve tamamlanma süresini,
 *    işlenme sırasını ve ortalamaları tablo olarak yazdırır.
 */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include "io_request.h"

#define CLIENT_GAP_MS 30

static IORequest requests[NUM_REQUESTS];

/* Tekrarlanabilir sonuçlar için sabit örnek veri seti.
 * {tür, öncelik (1 = en yüksek), sektör, işlem süresi ms} */
static const struct { ReqType type; int priority, sector, service_ms; }
SAMPLE[NUM_REQUESTS] = {
    { READ,  3, 120, 80  },
    { WRITE, 1, 455, 120 },
    { READ,  2,  37, 60  },
    { WRITE, 3, 890, 100 },
    { READ,  1, 210, 70  },
    { WRITE, 2, 640, 90  },
    { READ,  3, 999, 50  },
    { WRITE, 1,  15, 110 },
};

static double ms_between(const struct timespec *a, const struct timespec *b)
{
    return (b->tv_sec - a->tv_sec) * 1000.0 +
           (b->tv_nsec - a->tv_nsec) / 1e6;
}

static int cmp_by_finish(const void *x, const void *y)
{
    const IORequest *a = *(IORequest * const *)x, *b = *(IORequest * const *)y;
    double d = ms_between(&b->finish, &a->finish);
    return (d > 0) - (d < 0);
}

static void print_summary(const struct timespec *t0)
{
    IORequest *order[NUM_REQUESTS];
    double total_wait = 0, total_turn = 0;

    for (int i = 0; i < NUM_REQUESTS; i++)
        order[i] = &requests[i];
    qsort(order, NUM_REQUESTS, sizeof order[0], cmp_by_finish);

    printf("\n==================== SONUC TABLOSU ====================\n");
    printf("Sira  ID  Tur    Onc  Sektor  Varis(ms)  Islem(ms)  Bekleme(ms)  Tamamlanma(ms)\n");
    for (int i = 0; i < NUM_REQUESTS; i++) {
        IORequest *r = order[i];
        double wait = ms_between(&r->arrival, &r->start);
        double turn = ms_between(&r->arrival, &r->finish);
        total_wait += wait;
        total_turn += turn;
        printf("%4d  %2d  %-5s  %3d  %6d  %9.1f  %9d  %11.1f  %14.1f\n",
               i + 1, r->id, r->type == READ ? "READ" : "WRITE", r->priority,
               r->sector, ms_between(t0, &r->arrival), r->service_ms,
               wait, turn);
    }
    printf("-------------------------------------------------------\n");
    printf("Ortalama bekleme suresi    : %.1f ms\n", total_wait / NUM_REQUESTS);
    printf("Ortalama tamamlanma suresi : %.1f ms\n", total_turn / NUM_REQUESTS);
}

int main(void)
{
    pthread_t worker, clients[NUM_REQUESTS];
    struct timespec t0, gap = { 0, CLIENT_GAP_MS * 1000000L };

    printf("G/C Islem Kuyrugu Simulatoru - %d istek, 1 disk (worker)\n\n",
           NUM_REQUESTS);

    queue_init();
    clock_gettime(CLOCK_MONOTONIC, &t0);

    for (int i = 0; i < NUM_REQUESTS; i++) {
        requests[i].id         = i + 1;
        requests[i].type       = SAMPLE[i].type;
        requests[i].priority   = SAMPLE[i].priority;
        requests[i].sector     = SAMPLE[i].sector;
        requests[i].service_ms = SAMPLE[i].service_ms;
    }

    if (pthread_create(&worker, NULL, worker_thread, NULL) != 0) {
        perror("pthread_create(worker)");
        return EXIT_FAILURE;
    }

    for (int i = 0; i < NUM_REQUESTS; i++) {
        if (pthread_create(&clients[i], NULL, client_thread, &requests[i]) != 0) {
            perror("pthread_create(client)");
            return EXIT_FAILURE;
        }
        nanosleep(&gap, NULL);
    }

    for (int i = 0; i < NUM_REQUESTS; i++)
        pthread_join(clients[i], NULL);
    pthread_join(worker, NULL);

    print_summary(&t0);
    return EXIT_SUCCESS;
}
