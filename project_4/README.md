# Project 4: Multithreaded Library Book Reservation System

## Compilation

Compile the C source file with POSIX threads enabled (`-pthread`):

```bash
gcc -Wall -Wextra -pthread library_reservation.c -o library_reservation
```

## Execution

Run the compiled executable:

```bash
./library_reservation
```

## Inputs

The simulation generates `15` book reservation requests internally and routes them through a bounded shared queue of maximum capacity `5`:

```c
#define QUEUE_CAPACITY 5
#define TOTAL_REQUESTS 15
```

* **Producer thread:** Submits a new reservation request with a unique ID and book ID every `1` second, waiting on a condition variable when the queue reaches capacity `5`.
* **Consumer thread:** Dequeues and processes a request every `3` seconds (waiting when empty), approving **even** book IDs and rejecting **odd** book IDs.
* **Monitor thread:** Prints queue and reservation statistics every `4` seconds without racing with producer or consumer updates.

## Expected Output

Terminal output shows concurrent submission, condition waits, approval/rejection decisions, periodic monitor reports, and clean shutdown after all `15` requests are processed:

```text
[PRODUCER] Submitted reservation #1 (Book ID: 102) | Queue size: 1/5
[CONSUMER] Approved reservation #1 (Book ID: 102 - even) | Queue size: 0/5
[MONITOR] Submitted: 4 | Processed: 1 | Approved: 1 | Rejected: 0 | Queue: 3/5
...
[CONSUMER] Rejected reservation #2 (Book ID: 103 - odd) | Queue size: 0/5
[MONITOR] Final Stats — Submitted: 15 | Processed: 15 | Approved: ... | Rejected: ... | Queue: 0/5
[MAIN] All threads joined and synchronization primitives destroyed cleanly.
```
