/* Project 5: Concurrent TCP-Based University Event Registration System (Server)
 * Build: gcc -Wall -Wextra -pthread event_server.c -o event_server
 * Usage: ./event_server [port] */

#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define DEFAULT_PORT 9090
#define MAX_EVENTS 3
#define MAX_STUDENTS_PER_EVENT 32
#define MAX_REGISTERED_STUDENTS 15
#define MAX_ACTIVE_CLIENTS 64
#define BUF_SIZE 1024

typedef struct {
    int event_id;
    char name[64];
    int max_capacity;
    int registered_count;
    char registered_ids[MAX_STUDENTS_PER_EVENT][32];
} UniversityEvent;

typedef struct {
    int active;
    int sock_fd;
    char ip[INET_ADDRSTRLEN];
    int port;
    char student_id[32];
} ActiveClient;

typedef struct {
    UniversityEvent events[MAX_EVENTS];
    ActiveClient clients[MAX_ACTIVE_CLIENTS];
    pthread_mutex_t lock;
} ServerState;

typedef struct {
    ServerState *state;
    int client_fd;
    char ip[INET_ADDRSTRLEN];
    int port;
    int slot_index;
} ClientTask;

static const char *VALID_STUDENTS[MAX_REGISTERED_STUDENTS] = {
    "STU1001", "STU1002", "STU1003", "STU1004", "STU1005",
    "STU1006", "STU1007", "STU1008", "STU1009", "STU1010",
    "STU1011", "STU1012", "STU1013", "STU1014", "STU1015"
};

static void trim_line(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r' || s[len - 1] == ' ')) {
        s[--len] = '\0';
    }
}

static int is_authorized_student(const char *student_id) {
    for (int i = 0; i < MAX_REGISTERED_STUDENTS; i++) {
        if (strcmp(VALID_STUDENTS[i], student_id) == 0) {
            return 1;
        }
    }
    return 0;
}

static int send_all(int fd, const char *msg) {
    size_t total = 0;
    size_t len = strlen(msg);
    while (total < len) {
        ssize_t n = send(fd, msg + total, len - total, 0);
        if (n <= 0) {
            return -1;
        }
        total += (size_t)n;
    }
    return 0;
}

static int recv_line(int fd, char *out_buf, size_t max_len) {
    size_t idx = 0;
    while (idx + 1 < max_len) {
        char ch;
        ssize_t n = recv(fd, &ch, 1, 0);
        if (n == 0) {
            out_buf[idx] = '\0';
            return (idx > 0) ? 1 : 0;
        }
        if (n < 0) {
            return -1;
        }
        out_buf[idx++] = ch;
        if (ch == '\n') {
            break;
        }
    }
    out_buf[idx] = '\0';
    trim_line(out_buf);
    return 1;
}

static void format_events_list(ServerState *state, char *dest, size_t dest_size) {
    pthread_mutex_lock(&state->lock);
    size_t pos = 0;
    pos += (size_t)snprintf(dest + pos, dest_size - pos,
                            "EVENTS_BEGIN\nID | Event Name | Available / Max Capacity\n");
    for (int i = 0; i < MAX_EVENTS && pos < dest_size; i++) {
        int avail = state->events[i].max_capacity - state->events[i].registered_count;
        pos += (size_t)snprintf(dest + pos, dest_size - pos,
                                "%d | %s | %d available of %d\n",
                                state->events[i].event_id,
                                state->events[i].name,
                                avail,
                                state->events[i].max_capacity);
    }
    snprintf(dest + pos, dest_size - pos,
             "EVENTS_END (Enter Event ID to register, or 'q' to quit)\n");
    pthread_mutex_unlock(&state->lock);
}

static void handle_registration(ServerState *state, const char *student_id, int event_id,
                                char *reply, size_t reply_size) {
    pthread_mutex_lock(&state->lock);

    UniversityEvent *ev = NULL;
    for (int i = 0; i < MAX_EVENTS; i++) {
        if (state->events[i].event_id == event_id) {
            ev = &state->events[i];
            break;
        }
    }

    if (!ev) {
        pthread_mutex_unlock(&state->lock);
        snprintf(reply, reply_size, "ERROR: Event ID %d does not exist.\n", event_id);
        return;
    }

    for (int j = 0; j < ev->registered_count; j++) {
        if (strcmp(ev->registered_ids[j], student_id) == 0) {
            pthread_mutex_unlock(&state->lock);
            snprintf(reply, reply_size,
                     "REJECTED: Student %s is already registered for '%s' (ID %d).\n",
                     student_id, ev->name, ev->event_id);
            return;
        }
    }

    if (ev->registered_count >= ev->max_capacity || ev->registered_count >= MAX_STUDENTS_PER_EVENT) {
        pthread_mutex_unlock(&state->lock);
        snprintf(reply, reply_size,
                 "REJECTED: Event '%s' (ID %d) is full (%d/%d).\n",
                 ev->name, ev->event_id, ev->registered_count, ev->max_capacity);
        return;
    }

    strncpy(ev->registered_ids[ev->registered_count], student_id, 31);
    ev->registered_ids[ev->registered_count][31] = '\0';
    ev->registered_count++;
    int cur = ev->registered_count;
    int cap = ev->max_capacity;
    char ev_name[64];
    strncpy(ev_name, ev->name, sizeof(ev_name) - 1);
    ev_name[sizeof(ev_name) - 1] = '\0';

    pthread_mutex_unlock(&state->lock);

    printf("[REG] Student %s registered for Event %d (%s) [%d/%d]\n",
           student_id, event_id, ev_name, cur, cap);
    fflush(stdout);

    snprintf(reply, reply_size,
             "CONFIRMED: Student %s registered for '%s' (ID %d). Seats used: %d/%d.\n",
             student_id, ev_name, event_id, cur, cap);
}

static void *client_handler(void *arg) {
    ClientTask *task = (ClientTask *)arg;
    ServerState *state = task->state;
    int fd = task->client_fd;
    int slot = task->slot_index;
    char line[BUF_SIZE];
    char reply[BUF_SIZE];
    char auth_id[32] = {0};

    printf("[CONNECT] Client %s:%d connected (slot %d)\n", task->ip, task->port, slot);
    fflush(stdout);

    if (send_all(fd, "AUTH_PROMPT: Enter your Student ID:\n") < 0) {
        goto cleanup;
    }

    int r = recv_line(fd, line, sizeof(line));
    if (r <= 0) {
        printf("[DISCONNECT] Client %s:%d disconnected before authentication.\n", task->ip, task->port);
        fflush(stdout);
        goto cleanup;
    }

    if (!is_authorized_student(line)) {
        printf("[AUTH FAIL] Rejected unauthorized ID from %s:%d\n", task->ip, task->port);
        fflush(stdout);
        send_all(fd, "AUTH_FAILED: Unauthorized Student ID. Session terminated.\n");
        goto cleanup;
    }

    strncpy(auth_id, line, sizeof(auth_id) - 1);
    auth_id[sizeof(auth_id) - 1] = '\0';

    pthread_mutex_lock(&state->lock);
    strncpy(state->clients[slot].student_id, auth_id, sizeof(state->clients[slot].student_id) - 1);
    state->clients[slot].student_id[sizeof(state->clients[slot].student_id) - 1] = '\0';
    pthread_mutex_unlock(&state->lock);

    printf("[AUTH OK] Student %s authenticated from %s:%d\n", auth_id, task->ip, task->port);
    fflush(stdout);

    snprintf(reply, sizeof(reply), "AUTH_OK: Welcome, %.64s.\n", auth_id);
    if (send_all(fd, reply) < 0) {
        goto cleanup;
    }

    while (1) {
        format_events_list(state, reply, sizeof(reply));
        if (send_all(fd, reply) < 0) {
            printf("[DISCONNECT] Student %s (%s:%d) disconnected unexpectedly.\n",
                   auth_id, task->ip, task->port);
            fflush(stdout);
            break;
        }

        r = recv_line(fd, line, sizeof(line));
        if (r == 0) {
            printf("[DISCONNECT] Student %s (%s:%d) closed connection.\n",
                   auth_id, task->ip, task->port);
            fflush(stdout);
            break;
        }
        if (r < 0) {
            printf("[DISCONNECT] Read error from Student %s (%s:%d); closing session.\n",
                   auth_id, task->ip, task->port);
            fflush(stdout);
            break;
        }

        if (strcmp(line, "q") == 0 || strcmp(line, "Q") == 0 || strcmp(line, "quit") == 0) {
            send_all(fd, "SESSION_CLOSED\n");
            printf("[EXIT] Student %s (%s:%d) ended session.\n", auth_id, task->ip, task->port);
            fflush(stdout);
            break;
        }

        char *endptr = NULL;
        long ev_id = strtol(line, &endptr, 10);
        if (line[0] == '\0' || *endptr != '\0' || ev_id <= 0 || ev_id > 1000000) {
            send_all(fd, "ERROR: Please enter a numeric Event ID or 'q' to quit.\n");
            continue;
        }

        handle_registration(state, auth_id, (int)ev_id, reply, sizeof(reply));
        if (send_all(fd, reply) < 0) {
            printf("[DISCONNECT] Student %s (%s:%d) disconnected while sending response.\n",
                   auth_id, task->ip, task->port);
            fflush(stdout);
            break;
        }
    }

cleanup:
    close(fd);
    pthread_mutex_lock(&state->lock);
    state->clients[slot].active = 0;
    state->clients[slot].sock_fd = -1;
    state->clients[slot].student_id[0] = '\0';
    pthread_mutex_unlock(&state->lock);
    free(task);
    return NULL;
}

int main(int argc, char *argv[]) {
    int port = DEFAULT_PORT;
    if (argc >= 2) {
        port = atoi(argv[1]);
        if (port <= 0 || port > 65535) {
            fprintf(stderr, "Invalid port number.\n");
            return EXIT_FAILURE;
        }
    }

    signal(SIGPIPE, SIG_IGN);

    ServerState state;
    memset(&state, 0, sizeof(state));
    pthread_mutex_init(&state.lock, NULL);

    state.events[0] = (UniversityEvent){101, "AI Workshop", 5, 0, {{0}}};
    state.events[1] = (UniversityEvent){102, "Cybersecurity Seminar", 4, 0, {{0}}};
    state.events[2] = (UniversityEvent){103, "Research Conference", 6, 0, {{0}}};

    for (int i = 0; i < MAX_ACTIVE_CLIENTS; i++) {
        state.clients[i].sock_fd = -1;
    }

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons((uint16_t)port);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(server_fd);
        return EXIT_FAILURE;
    }

    if (listen(server_fd, 16) < 0) {
        perror("listen");
        close(server_fd);
        return EXIT_FAILURE;
    }

    printf("University Event Registration Server listening on port %d...\n", port);
    fflush(stdout);

    while (1) {
        struct sockaddr_in cli_addr;
        socklen_t cli_len = sizeof(cli_addr);
        int cli_fd = accept(server_fd, (struct sockaddr *)&cli_addr, &cli_len);
        if (cli_fd < 0) {
            perror("accept");
            continue;
        }

        pthread_mutex_lock(&state.lock);
        int slot = -1;
        for (int i = 0; i < MAX_ACTIVE_CLIENTS; i++) {
            if (!state.clients[i].active) {
                slot = i;
                state.clients[i].active = 1;
                state.clients[i].sock_fd = cli_fd;
                inet_ntop(AF_INET, &cli_addr.sin_addr, state.clients[i].ip, INET_ADDRSTRLEN);
                state.clients[i].port = ntohs(cli_addr.sin_port);
                break;
            }
        }
        pthread_mutex_unlock(&state.lock);

        if (slot < 0) {
            send_all(cli_fd, "ERROR: Server at maximum client capacity.\n");
            close(cli_fd);
            continue;
        }

        ClientTask *task = malloc(sizeof(ClientTask));
        if (!task) {
            close(cli_fd);
            continue;
        }
        task->state = &state;
        task->client_fd = cli_fd;
        strncpy(task->ip, state.clients[slot].ip, INET_ADDRSTRLEN);
        task->port = state.clients[slot].port;
        task->slot_index = slot;

        pthread_t tid;
        if (pthread_create(&tid, NULL, client_handler, task) != 0) {
            perror("pthread_create");
            free(task);
            close(cli_fd);
            pthread_mutex_lock(&state.lock);
            state.clients[slot].active = 0;
            pthread_mutex_unlock(&state.lock);
            continue;
        }
        pthread_detach(tid);
    }

    close(server_fd);
    pthread_mutex_destroy(&state.lock);
    return EXIT_SUCCESS;
}
