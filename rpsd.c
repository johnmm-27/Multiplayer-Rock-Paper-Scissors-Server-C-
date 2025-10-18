#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h>
#include <signal.h>
#include <sys/wait.h>
#include "network.h"

#define BUFLEN 512
#define MAX_PLAYERS 100


// Player info struct
typedef struct {
    int fd;             
    char name[BUFLEN];  // Players name
} Player;

Player unmatched = { .fd = -1 };               // List of players waiting
char active_names[MAX_PLAYERS][BUFLEN];         // List of connected players
int active_count = 0;                           // # of active players



// Helper functions
void send_message(int fd, const char *msg) {
    write(fd, msg, strlen(msg));
}


int read_message(int fd, char *buf, size_t size) {
    int bytes = read(fd, buf, size - 1);
    if (bytes > 0) buf[bytes] = '\0';
    return bytes;
}


void parse_message(const char *msg, char *type, char *arg1) {
    sscanf(msg, "%c|%511[^|]|", type, arg1);
}


// Determines RPS game result and returns either:
// 0 = draw
// 1 = p1 wins
// -1 = p2 wins
int rps_result(const char *m1, const char *m2) {
    if (strcmp(m1, m2) == 0) return 0;

    if ((strcmp(m1, "ROCK") == 0 && strcmp(m2, "SCISSORS") == 0) ||
        (strcmp(m1, "SCISSORS") == 0 && strcmp(m2, "PAPER") == 0) ||
        (strcmp(m1, "PAPER") == 0 && strcmp(m2, "ROCK") == 0)) return 1;
    return -1;
}


// Check if name exists
int name_exists(const char *name) {
    for (int i = 0; i < active_count; i++) {
        if (strcmp(name, active_names[i]) == 0) return 1;
    }
    return 0;
}

// Adds player name to active list
void add_name(const char *name) {
    if (active_count < MAX_PLAYERS) {
        strncpy(active_names[active_count++], name, BUFLEN);
    }
}

// Removes player name from active list
void remove_name(const char *name) {
    for (int i = 0; i < active_count; i++) {
        if (strcmp(name, active_names[i]) == 0) {
            for (int j = i; j < active_count - 1; j++) {
                strcpy(active_names[j], active_names[j + 1]);
            }
            active_count--;
            break;
        }
    }
}


// Handles match between two players
void play_game(Player p1, Player p2) {
    char buf[BUFLEN], type, move1[BUFLEN], move2[BUFLEN];
    int running = 1;

    while (running) {

        // Send start message players
        char begin1[BUFLEN], begin2[BUFLEN];
        snprintf(begin1, BUFLEN, "B|%s||", p2.name);
        snprintf(begin2, BUFLEN, "B|%s||", p1.name);
        send_message(p1.fd, begin1);
        send_message(p2.fd, begin2);


        // Read moves from both players
        int bytes1 = read_message(p1.fd, buf, BUFLEN);
        if (bytes1 <= 0) {
            printf("[Server] %s has disconnected, sending forfeit to %s\n", p1.name, p2.name);
            send_message(p2.fd, "R|F|||");
            close(p1.fd);
            close(p2.fd);
            remove_name(p1.name);
            remove_name(p2.name);
            exit(0);
        }
        parse_message(buf, &type, move1);
        printf("[Server] %s played %s\n", p1.name, move1);

        int bytes2 = read_message(p2.fd, buf, BUFLEN);
        if (bytes2 <= 0) {
            printf("[Server] %s has disconnected, winner is %s\n", p2.name, p1.name);
            send_message(p1.fd, "R|F|||");
            close(p1.fd);
            close(p2.fd);
            remove_name(p1.name);
            remove_name(p2.name);
            exit(0);
        }
        parse_message(buf, &type, move2);
        printf("[Server] %s played %s\n", p2.name, move2);

        int result = rps_result(move1, move2);

        char r1[BUFLEN], r2[BUFLEN];
        if (result == 0) {
            snprintf(r1, BUFLEN, "R|D|%s||", move2);
            snprintf(r2, BUFLEN, "R|D|%s||", move1);
        } else if (result == 1) {
            snprintf(r1, BUFLEN, "R|W|%s||", move2);
            snprintf(r2, BUFLEN, "R|L|%s||", move1);
        } else {
            snprintf(r1, BUFLEN, "R|L|%s||", move2);
            snprintf(r2, BUFLEN, "R|W|%s||", move1);
        }

        send_message(p1.fd, r1);
        send_message(p2.fd, r2);


        // Logs for round results
        if (result == 0) {
            printf("[Server] Result of round: Draw between %s and %s\n", p1.name, p2.name);
        } else if (result == 1) {
            printf("[Server] Result of round: %s wins over %s\n", p1.name, p2.name);
        } else {
            printf("[Server] Result of round: %s wins over %s\n", p2.name, p1.name);
        }

        // Handles (C)ontinue and (Q)uit
        bytes1 = read_message(p1.fd, buf, BUFLEN);
        if (bytes1 <= 0 || buf[0] != 'C') {
            running = 0;
        }

        bytes2 = read_message(p2.fd, buf, BUFLEN);
        if (bytes2 <= 0 || buf[0] != 'C') {
            running = 0;
        }
    }

    printf("[Server] Match has ended between %s and %s\n", p1.name, p2.name);

    close(p1.fd);
    close(p2.fd);
    remove_name(p1.name);
    remove_name(p2.name);
    exit(0);
}


// SIGCHLD handler to reap child processes
void sigchld_handler(int signum) {
    while (waitpid(-1, NULL, WNOHANG) > 0);
}




int main(int argc, char **argv) {

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        return EXIT_FAILURE;
    }

    signal(SIGCHLD, sigchld_handler);
    int listener = listen_inet(argv[1]);
    if (listener < 0) {
        perror("listen_inet");
        return EXIT_FAILURE;
    }
    printf("[Server] Listening on port %s\n", argv[1]);

    while (1) {
        Player p;
        p.fd = accept(listener, NULL, NULL);

        char buf[BUFLEN], type, name[BUFLEN];
        read_message(p.fd, buf, BUFLEN);
        parse_message(buf, &type, name);
        strcpy(p.name, name);
        printf("[Server] A new player has connected: %s\n", p.name);

        // Check for duplicate name
        if (name_exists(name)) {
            send_message(p.fd, "R|L|Logged in||");
            close(p.fd);
            continue;
        }

        add_name(name);
        send_message(p.fd, "W|1||");

        // Match players
        if (unmatched.fd == -1) {
            unmatched = p;
        } else {
            Player p1 = unmatched;
            Player p2 = p;
            unmatched.fd = -1;

            printf("[Server] Match has started between %s and %s\n", p1.name, p2.name);

            if (fork() == 0) {
                close(listener);
                play_game(p1, p2);
            } else {
                close(p1.fd);
                close(p2.fd);
            }
        }
    }

    close(listener);
    return 0;
}
