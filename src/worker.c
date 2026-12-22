/*
 * worker.c - G/Ç isteklerini kuyruktan alıp işleyen thread
 * Sorumlu: Burak Nizam
 *
 * Tek bir worker thread, tek bir disk kafasını temsil eder. Disk aynı anda
 * yalnızca bir isteğe hizmet verebildiği için istekler kuyruktan teker teker,
 * öncelik sırasına göre (queue_pop) alınır ve işlenir.
 *
 * Her istek için:
 *   start  = worker isteği kuyruktan aldığı an
 *   finish = simüle edilen disk işlemi bittiği an
 *   bekleme süresi    = start  - arrival
 *   tamamlanma süresi = finish - arrival   (turnaround)
 */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <time.h>
#include <errno.h>
#include "io_request.h"

/* İki zaman damgası arasındaki farkı milisaniye cinsinden döndürür. */
static double ms_between(const struct timespec *a, const struct timespec *b)
{
    return (b->tv_sec - a->tv_sec) * 1000.0 +
           (b->tv_nsec - a->tv_nsec) / 1e6;
}

/* Verilen milisaniye kadar bekler; sinyalle kesilirse kalan süreyi tamamlar. */
static void sleep_ms(int ms)
{
    struct timespec ts = { ms / 1000, (long)(ms % 1000) * 1000000L };
    while (nanosleep(&ts, &ts) == -1 && errno == EINTR)
        ;
}

/*
 * Worker thread'in giriş noktası.
 * arg: kullanılmıyor (NULL verilebilir).
 *
 * NUM_REQUESTS adet isteği işledikten sonra sonlanır. queue_pop() kuyruk
 * boşken bloklayabilir veya NULL dönebilir; iki durum da desteklenir.
 * NULL dönerse 1 ms bekleyip tekrar dener.
 */
void *worker_thread(void *arg)
{
    (void)arg;
    int processed = 0;

    while (processed < NUM_REQUESTS) {
        IORequest *r = queue_pop();
        if (r == NULL) {           /* kuyruk şu an boş, yeni istek bekle */
            sleep_ms(1);
            continue;
        }

        clock_gettime(CLOCK_MONOTONIC, &r->start);
        printf("[WORKER] Istek #%d alindi  | %-5s | oncelik %d | sektor %4d | "
               "bekleme %7.1f ms\n",
               r->id, r->type == READ ? "READ" : "WRITE", r->priority,
               r->sector, ms_between(&r->arrival, &r->start));
        fflush(stdout);

        sleep_ms(r->service_ms);   /* disk okuma/yazma işlemini simüle et */

        clock_gettime(CLOCK_MONOTONIC, &r->finish);
        printf("[WORKER] Istek #%d bitti   | islem %4d ms | tamamlanma %7.1f ms\n",
               r->id, r->service_ms, ms_between(&r->arrival, &r->finish));
        fflush(stdout);

        processed++;
    }

    printf("[WORKER] Tum istekler islendi (%d/%d).\n", processed, NUM_REQUESTS);
    return NULL;
}
