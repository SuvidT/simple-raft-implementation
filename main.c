
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "hashmap.h"

#define PORT 8080
#define BUFFER_SIZE 2048
#define HASHMAP_FILE "hashmap.dat"

typedef enum { FOLLOWER, LEADER } raft_state_e;

typedef struct {
    raft_state_e state;
    HashMap *hashmap;
} raft_server_t;

raft_server_t *raft;

int raft_submit_command(raft_server_t *r, const char* buffer) {
    if (r->state != LEADER) {
        return -1;
    }

    char command[32], key[256], value[1024];
    int items = sscanf(buffer, "%s %s %s", command, key, value);

    if (strcmp(command, "INSERT") == 0 && items >= 3) {
        printf("Applying command: INSERT %s -> %s\n", key, value);
        hashmap_insert(r->hashmap, key, value);
    } else if (strcmp(command, "DELETE") == 0 && items >= 2) {
        printf("Applying command: DELETE %s\n", key);
        hashmap_delete(r->hashmap, key);
    } else {
        return -1;
    }

    if (hashmap_save(r->hashmap, HASHMAP_FILE) != 0) {
        fprintf(stderr, "CRITICAL: Failed to save hashmap state!\n");
    }

    return 0;
}

void handle_client(int client_socket) {
    char buffer[BUFFER_SIZE] = {0};
    int bytes_read;

    bytes_read = read(client_socket, buffer, BUFFER_SIZE - 1);
    if (bytes_read <= 0) {
        close(client_socket);
        return;
    }
    buffer[strcspn(buffer, "\r\n")] = 0;

    char command[32];
    sscanf(buffer, "%s", command);

    if (strcmp(command, "LOOKUP") == 0) {
        if (raft->state != LEADER) {
            char *msg = "ERROR: Not the leader. Please try another node.\n";
            write(client_socket, msg, strlen(msg));
        } else {
            char key[256];
            sscanf(buffer, "%*s %s", key);
            char *value = hashmap_lookup(raft->hashmap, key);
            char response[BUFFER_SIZE];
            if (value) {
                snprintf(response, sizeof(response), "OK: %s\n", value);
            } else {
                snprintf(response, sizeof(response), "NOT_FOUND\n");
            }
            write(client_socket, response, strlen(response));
        }
    } else if (strcmp(command, "INSERT") == 0 || strcmp(command, "DELETE") == 0) {
        int result = raft_submit_command(raft, buffer);
        if (result == 0) {
            char *msg = "OK: Command applied and state saved.\n";
            write(client_socket, msg, strlen(msg));
        } else {
            char *msg = "ERROR: Could not process command. This node may not be the leader or command was invalid.\n";
            write(client_socket, msg, strlen(msg));
        }
    } else {
        char *msg = "ERROR: Unknown command. Use INSERT, DELETE, or LOOKUP.\n";
        write(client_socket, msg, strlen(msg));
    }

    close(client_socket);
}

int main() {
    raft = malloc(sizeof(raft_server_t));
    raft->state = LEADER;
    raft->hashmap = hashmap_load(HASHMAP_FILE);
    if (!raft->hashmap) {
        fprintf(stderr, "Failed to load or create hashmap. Exiting.\n");
        return 1;
    }

    int server_fd, client_socket;
    struct sockaddr_in address;
    int opt = 1;
    socklen_t addrlen = sizeof(address);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }
    if (listen(server_fd, 3) < 0) {
        perror("listen failed");
        exit(EXIT_FAILURE);
    }
    printf("Server listening on port %d\n", PORT);

    while (1) {
        client_socket = accept(server_fd, (struct sockaddr *)&address, &addrlen);
        if (client_socket < 0) {
            perror("accept failed");
            continue;
        }
        handle_client(client_socket);
    }

    hashmap_destroy(raft->hashmap);
    free(raft);
    close(server_fd);

    return 0;
}
