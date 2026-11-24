/* ============================================================================
 * Project 4: Developing a Multithreaded Library Book Reservation System in C
 * Threads    :
 *   1. Student (Producer) - creates 15 reservation requests (1s per request)
 *   2. Staff (Consumer)   - processes & approves/rejects requests (3s/request)
 *   3. Monitor            - prints live statistics every 4 seconds
 * Sync       : pthread_mutex_t + pthread_cond_t over a bounded circular buffer
 *              of capacity 5.
 * ============================================================================ */

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define QUEUE_CAPACITY 5
#define TOTAL_REQUESTS 15

typedef struct {
    int reservation_id;
    int book_id;
} ReservationRequest;

typedef struct {
    ReservationRequest buffer[QUEUE_CAPACITY];
    int head;                  /* Index of next item to dequeue */
    int tail;                  /* Index of next free slot to enqueue */
    int count;                 /* Current number of pending reservations */

    int submitted_count;       /* Total reservations submitted by student */
    int processed_count;       /* Total reservations processed by staff */
    int approved_count;        /* Total approved (even book_id) */
    int rejected_count;        /* Total rejected (odd book_id) */
    int shutdown;              /* Set to 1 once all 15 requests are processed */

    pthread_mutex_t lock;      /* Guards all queue fields and statistics above */
    pthread_cond_t not_full;   /* Signaled when an item is removed from queue */
    pthread_cond_t not_empty;  /* Signaled when an item is added or shutdown occurs */
} ReservationSystem;

/* Helper: formats timestamp in seconds since start for clear concurrency logs */
static long elapsed_sec(long start_time) {
    return (long)time(NULL) - start_time;
}

/* ============================================================================
 * Student (Producer) Thread Function
 * - Generates 15 unique reservation requests with book IDs.
 * - Takes 1 second per submission.
 * - Waits on 'not_full' condition variable when queue has 5 items.
 * - Signals 'not_empty' after enqueuing a request.
 * ============================================================================ */
void *student_producer(void *arg) {
    ReservationSystem *sys = (ReservationSystem *)arg;
    long t0 = (long)time(NULL);

    for (int i = 1; i <= TOTAL_REQUESTS; i++) {
        sleep(1); /* Simulates time taken by student to submit a reservation */

        ReservationRequest req;
        req.reservation_id = i;
        /* Mix of even (available) and odd (unavailable) book IDs */
        req.book_id = 100 + (i * 3);

        pthread_mutex_lock(&sys->lock);

        /* Wait while queue is full and system is not shutting down */
        while (sys->count == QUEUE_CAPACITY && !sys->shutdown) {
            printf("[t=%2lds] [Student] Queue FULL (%d/%d). Waiting for space...\n",
                   elapsed_sec(t0), sys->count, QUEUE_CAPACITY);
            fflush(stdout);
            /* Atomically releases sys->lock and sleeps until signaled */
            pthread_cond_wait(&sys->not_full, &sys->lock);
        }

        if (sys->shutdown) {
            pthread_mutex_unlock(&sys->lock);
            break;
        }

        /* Insert reservation into circular buffer at tail */
        sys->buffer[sys->tail] = req;
        sys->tail = (sys->tail + 1) % QUEUE_CAPACITY;
        sys->count++;
        sys->submitted_count++;

        printf("[t=%2lds] [Student] Submitted Res #%d (Book #%d) | Queue: %d/%d\n",
               elapsed_sec(t0), req.reservation_id, req.book_id,
               sys->count, QUEUE_CAPACITY);
        fflush(stdout);

        /* Wake staff thread waiting for work */
        pthread_cond_signal(&sys->not_empty);
        pthread_mutex_unlock(&sys->lock);
    }

    printf("[t=%2lds] [Student] Finished submitting all %d requests.\n",
           elapsed_sec(t0), TOTAL_REQUESTS);
    fflush(stdout);
    return NULL;
}

/* ============================================================================
 * Library Staff (Consumer) Thread Function
 * - Dequeues reservation requests from shared circular buffer.
 * - Waits on 'not_empty' when queue is empty until work arrives or shutdown.
 * - Takes 3 seconds per reservation.
 * - Even book_id => APPROVED; odd book_id => REJECTED.
 * - Signals 'not_full' after freeing a queue slot.
 * ============================================================================ */
void *staff_consumer(void *arg) {
    ReservationSystem *sys = (ReservationSystem *)arg;
    long t0 = (long)time(NULL);

    while (1) {
        pthread_mutex_lock(&sys->lock);

        /* Wait while queue is empty and more reservations are still expected */
        while (sys->count == 0 && !sys->shutdown) {
            printf("[t=%2lds] [Staff]   Queue EMPTY. Waiting for reservations...\n",
                   elapsed_sec(t0));
            fflush(stdout);
            pthread_cond_wait(&sys->not_empty, &sys->lock);
        }

        /* Exit cleanly once all 15 requests have been processed and shutdown is set */
        if (sys->count == 0 && sys->shutdown) {
            pthread_mutex_unlock(&sys->lock);
            break;
        }

        /* Remove reservation from circular buffer at head */
        ReservationRequest req = sys->buffer[sys->head];
        sys->head = (sys->head + 1) % QUEUE_CAPACITY;
        sys->count--;

        /* Notify producer that a slot is now free */
        pthread_cond_signal(&sys->not_full);
        pthread_mutex_unlock(&sys->lock);

        /* Simulate 3 seconds required by staff to verify and process request */
        sleep(3);

        /* Determine availability: even book_id = available (approved), odd = unavailable */
        int approved = (req.book_id % 2 == 0);

        pthread_mutex_lock(&sys->lock);
        sys->processed_count++;
        if (approved) {
            sys->approved_count++;
            printf("[t=%2lds] [Staff]   APPROVED Res #%d (Book #%d is available) | Processed: %d/%d\n",
                   elapsed_sec(t0), req.reservation_id, req.book_id,
                   sys->processed_count, TOTAL_REQUESTS);
        } else {
            sys->rejected_count++;
            printf("[t=%2lds] [Staff]   REJECTED Res #%d (Book #%d is unavailable) | Processed: %d/%d\n",
                   elapsed_sec(t0), req.reservation_id, req.book_id,
                   sys->processed_count, TOTAL_REQUESTS);
        }

        /* If all 15 reservations have now been processed, trigger graceful shutdown */
        if (sys->processed_count >= TOTAL_REQUESTS) {
            sys->shutdown = 1;
            pthread_cond_broadcast(&sys->not_empty);
            pthread_cond_broadcast(&sys->not_full);
        }
        fflush(stdout);
        pthread_mutex_unlock(&sys->lock);
    }

    printf("[t=%2lds] [Staff]   Finished processing all reservations.\n",
           elapsed_sec(t0));
    fflush(stdout);
    return NULL;
}

/* ============================================================================
 * Monitoring Thread Function
 * - Wakes every 4 seconds.
 * - Locks sys->lock briefly to snapshot counters and queue size safely.
 * - Stops cleanly once shutdown is signaled.
 * ============================================================================ */
void *monitor_thread(void *arg) {
    ReservationSystem *sys = (ReservationSystem *)arg;
    long t0 = (long)time(NULL);

    while (1) {
        sleep(4);

        pthread_mutex_lock(&sys->lock);
        int done = sys->shutdown;
        int sub = sys->submitted_count;
        int proc = sys->processed_count;
        int app = sys->approved_count;
        int rej = sys->rejected_count;
        int qsz = sys->count;
        pthread_mutex_unlock(&sys->lock);

        printf("\n[t=%2lds] === MONITOR REPORT ===\n", elapsed_sec(t0));
        printf("  Submitted : %d | Processed: %d | Approved: %d | Rejected: %d | Queue: %d/%d\n\n",
               sub, proc, app, rej, qsz, QUEUE_CAPACITY);
        fflush(stdout);

        if (done) {
            break;
        }
    }

    printf("[t=%2lds] [Monitor] Stopping cleanly after system shutdown.\n",
           elapsed_sec(t0));
    fflush(stdout);
    return NULL;
}

int main(void) {
    ReservationSystem sys = {
        .head = 0,
        .tail = 0,
        .count = 0,
        .submitted_count = 0,
        .processed_count = 0,
        .approved_count = 0,
        .rejected_count = 0,
        .shutdown = 0
    };

    if (pthread_mutex_init(&sys.lock, NULL) != 0) {
        perror("pthread_mutex_init failed");
        return EXIT_FAILURE;
    }
    if (pthread_cond_init(&sys.not_full, NULL) != 0) {
        perror("pthread_cond_init(not_full) failed");
        pthread_mutex_destroy(&sys.lock);
        return EXIT_FAILURE;
    }
    if (pthread_cond_init(&sys.not_empty, NULL) != 0) {
        perror("pthread_cond_init(not_empty) failed");
        pthread_cond_destroy(&sys.not_full);
        pthread_mutex_destroy(&sys.lock);
        return EXIT_FAILURE;
    }

    pthread_t prod_tid, cons_tid, mon_tid;

    if (pthread_create(&prod_tid, NULL, student_producer, &sys) != 0 ||
        pthread_create(&cons_tid, NULL, staff_consumer, &sys) != 0 ||
        pthread_create(&mon_tid, NULL, monitor_thread, &sys) != 0) {
        perror("pthread_create failed");
        sys.shutdown = 1;
        pthread_cond_broadcast(&sys.not_full);
        pthread_cond_broadcast(&sys.not_empty);
        pthread_cond_destroy(&sys.not_empty);
        pthread_cond_destroy(&sys.not_full);
        pthread_mutex_destroy(&sys.lock);
        return EXIT_FAILURE;
    }

    /* Wait for all worker and monitoring threads to finish */
    pthread_join(prod_tid, NULL);
    pthread_join(cons_tid, NULL);
    pthread_join(mon_tid, NULL);

    /* Print final summary before cleaning up synchronization primitives */
    printf("=== FINAL LIBRARY RESERVATION SUMMARY ===\n");
    printf("Total reservations submitted : %d\n", sys.submitted_count);
    printf("Total reservations processed : %d\n", sys.processed_count);
    printf("Approved reservations        : %d\n", sys.approved_count);
    printf("Rejected reservations        : %d\n", sys.rejected_count);
    printf("Final queue size             : %d\n", sys.count);

    pthread_cond_destroy(&sys.not_empty);
    pthread_cond_destroy(&sys.not_full);
    pthread_mutex_destroy(&sys.lock);

    return EXIT_SUCCESS;
}
