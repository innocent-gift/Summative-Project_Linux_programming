/* Project 5: Concurrent TCP-Based University Event Registration System (Client)
 * Build: gcc -Wall -Wextra event_client.c -o event_client
 * Usage: ./event_client [server_ip] [port] */

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define DEFAULT_IP "127.0.0.1"
#define DEFAULT_PORT 9090
#define BUF_SIZE 1024

static void trim_line(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[--len] = '\0';
    }
}

static int send_line(int fd, const char *text) {
    char out[BUF_SIZE];
    int n = snprintf(out, sizeof(out), "%s\n", text);
    if (n <= 0 || (size_t)n >= sizeof(out)) {
        return -1;
    }
    size_t sent = 0;
    while (sent < (size_t)n) {
        ssize_t w = send(fd, out + sent, (size_t)n - sent, 0);
        if (w <= 0) {
            return -1;
        }
        sent += (size_t)w;
    }
    return 0;
}

static int read_server_block(int fd) {
    char line[BUF_SIZE];
    while (1) {
        size_t idx = 0;
        while (idx + 1 < sizeof(line)) {
            char ch;
            ssize_t r = recv(fd, &ch, 1, 0);
            if (r == 0) {
                if (idx > 0) {
                    line[idx] = '\0';
                    printf("%s", line);
                }
                return 0;
            }
            if (r < 0) {
                perror("recv");
                return -1;
            }
            line[idx++] = ch;
            if (ch == '\n') {
                break;
            }
        }
        line[idx] = '\0';
        printf("%s", line);
        fflush(stdout);

        if (strncmp(line, "AUTH_PROMPT:", 12) == 0 ||
            strncmp(line, "AUTH_FAILED:", 12) == 0 ||
            strncmp(line, "AUTH_OK:", 8) == 0 ||
            strncmp(line, "EVENTS_END", 10) == 0 ||
            strncmp(line, "CONFIRMED:", 10) == 0 ||
            strncmp(line, "REJECTED:", 9) == 0 ||
            strncmp(line, "ERROR:", 6) == 0 ||
            strncmp(line, "SESSION_CLOSED", 14) == 0) {
            return 1;
        }
    }
}

int main(int argc, char *argv[]) {
    const char *server_ip = (argc >= 2) ? argv[1] : DEFAULT_IP;
    int port = (argc >= 3) ? atoi(argv[2]) : DEFAULT_PORT;

    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }

    struct sockaddr_in serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons((uint16_t)port);

    if (inet_pton(AF_INET, server_ip, &serv_addr.sin_addr) <= 0) {
        fprintf(stderr, "Invalid server IP address: %s\n", server_ip);
        close(sock_fd);
        return EXIT_FAILURE;
    }

    if (connect(sock_fd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("connect");
        close(sock_fd);
        return EXIT_FAILURE;
    }

    if (read_server_block(sock_fd) <= 0) {
        close(sock_fd);
        return EXIT_FAILURE;
    }

    char student_id[128];
    printf("Student ID: ");
    fflush(stdout);
    if (!fgets(student_id, sizeof(student_id), stdin)) {
        close(sock_fd);
        return EXIT_FAILURE;
    }
    trim_line(student_id);

    if (send_line(sock_fd, student_id) < 0) {
        perror("send");
        close(sock_fd);
        return EXIT_FAILURE;
    }

    char auth_resp[BUF_SIZE];
    ssize_t n = recv(sock_fd, auth_resp, sizeof(auth_resp) - 1, 0);
    if (n <= 0) {
        printf("Server closed connection during authentication.\n");
        close(sock_fd);
        return EXIT_FAILURE;
    }
    auth_resp[n] = '\0';
    printf("%s", auth_resp);
    fflush(stdout);

    if (strncmp(auth_resp, "AUTH_OK:", 8) != 0) {
        close(sock_fd);
        return EXIT_FAILURE;
    }

    while (1) {
        if (read_server_block(sock_fd) <= 0) {
            printf("Connection closed by server.\n");
            break;
        }

        char choice[128];
        printf("Select Event ID (or 'q' to exit): ");
        fflush(stdout);
        if (!fgets(choice, sizeof(choice), stdin)) {
            break;
        }
        trim_line(choice);

        if (send_line(sock_fd, choice) < 0) {
            perror("send");
            break;
        }

        if (strcmp(choice, "q") == 0 || strcmp(choice, "Q") == 0 || strcmp(choice, "quit") == 0) {
            char end_msg[BUF_SIZE];
            ssize_t r = recv(sock_fd, end_msg, sizeof(end_msg) - 1, 0);
            if (r > 0) {
                end_msg[r] = '\0';
            }
            break;
        }

        if (read_server_block(sock_fd) <= 0) {
            printf("Connection closed by server.\n");
            break;
        }
    }

    close(sock_fd);
    printf("Registration session closed. Goodbye, %s.\n", student_id);
    return EXIT_SUCCESS;
}
