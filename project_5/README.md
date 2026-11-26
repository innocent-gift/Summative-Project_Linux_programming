# Project 5: Concurrent TCP University Event Registration System

## Compilation

Compile the TCP server (with POSIX threads) and client binaries:

```bash
gcc -Wall -Wextra -pthread event_server.c -o event_server
gcc -Wall -Wextra event_client.c -o event_client
```

## Execution

Start the server in a terminal (optionally saving output to `server.log`):

```bash
./event_server | tee server.log
```

In one or more separate terminals (5+ simultaneous clients for concurrency testing), launch the client:

```bash
./event_client
```

## Inputs

* **Authentication:** Student IDs in the range `STU1001`–`STU1015` are accepted; other IDs (such as `101` or `1`) test authentication rejection.
* **Event selection & session control:** Event IDs `101` (AI Workshop, cap `5`), `102` (Cybersecurity Seminar, cap `4`), and `103` (Research Conference, cap `6`), duplicate event choices, full-capacity registration attempts, `q` to exit cleanly, or abrupt client disconnects.

```text
Student ID: STU1001
101
101
q
```

## Expected Output

The client displays authentication status, available event capacities, and registration confirmations or rejections:

```text
AUTH_PROMPT: Enter your Student ID:
Student ID: STU1001
AUTH_OK: Welcome, STU1001.
EVENTS_BEGIN
ID | Event Name | Available / Max Capacity
101 | AI Workshop | 5 available of 5
102 | Cybersecurity Seminar | 4 available of 4
103 | Research Conference | 6 available of 6
EVENTS_END (Enter Event ID to register, or 'q' to quit)
101
REGISTERED: Confirmed seat for event 101 (AI Workshop).
101
REJECTED: Already registered for event 101.
q
Registration session closed. Goodbye, STU1001.
```

The server logs connections, authentication outcomes, mutex-protected registrations, capacity/duplicate rejections, and disconnections:

```text
University Event Registration Server listening on port 9090...
[CONNECT] Client 127.0.0.1:57686 connected (slot 0)
[AUTH OK] Student STU1001 authenticated from 127.0.0.1:57686
[REG] STU1001 registered for event 101 (4/5 remaining)
```
