/*
 * Server.c
 * 
 * Description: 
 * A Multi-threaded TCP Echo Server.
 * - Listens on localhost (127.0.0.1).
 * - Creates a new thread for each client connection.
 * - Converts received lowercase letters to uppercase.
 * - Maintains a global client counter protected by a Mutex.
 * - Handles partial reads/writes for robustness.
 * 
 * Author: [Your Name]
 * Date: 01-02-2026
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <ctype.h>
#include <signal.h>

#define PORT 8080
#define BUFFER_SIZE 4096
#define LISTEN_BACKLOG 10

// Global variables
int active_clients = 0;
pthread_mutex_t client_count_mutex = PTHREAD_MUTEX_INITIALIZER;

/**
 * Function: handle_client
 * ---------------------
 * Handles the communication with a single client.
 * 
 * socket_desc: A pointer to the integer file descriptor of the client socket.
 * 
 * Logic:
 * 1. Updates global client count (Thread Safe).
 * 2. Reads data from client in a loop.
 * 3. Processes data (toUpper).
 * 4. Sends data back (handling partial writes).
 * 5. Cleans up resources and updates count on exit.
 */
void *handle_client(void *socket_desc) {
    int client_sock = *(int*)socket_desc;
    free(socket_desc); // Free the memory allocated in main

    char buffer[BUFFER_SIZE];
    ssize_t read_size;

    // Critical Section: Increment client counter
    pthread_mutex_lock(&client_count_mutex);
    active_clients++;
    printf("[Server] Client connected. Active clients: %d\n", active_clients);
    pthread_mutex_unlock(&client_count_mutex);

    // Loop to receive data
    // recv() returns 0 if client disconnects gracefully, -1 on error
    while ((read_size = recv(client_sock, buffer, BUFFER_SIZE, 0)) > 0) {
        
        // Process data: Convert to Uppercase
        for (int i = 0; i < read_size; i++) {
            if (islower(buffer[i])) {
                buffer[i] = toupper(buffer[i]);
            }
        }

        // Send data back (Echo)
        // Handling partial writes: loop until all bytes are sent
        ssize_t total_sent = 0;
        ssize_t sent_now;
        while (total_sent < read_size) {
            sent_now = send(client_sock, buffer + total_sent, read_size - total_sent, 0);
            if (sent_now == -1) {
                perror("[Server] Send failed");
                break;
            }
            total_sent += sent_now;
        }
    }

    if (read_size == -1) {
        perror("[Server] Recv failed");
    }

    // Critical Section: Decrement client counter
    pthread_mutex_lock(&client_count_mutex);
    active_clients--;
    printf("[Server] Client disconnected. Active clients: %d\n", active_clients);
    pthread_mutex_unlock(&client_count_mutex);

    close(client_sock);
    return NULL;
}

int main() {
    int server_fd, client_sock, *new_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_addr_len = sizeof(client_addr);

    // 1. Create Socket
    // AF_INET: IPv4, SOCK_STREAM: TCP
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("[Server] Could not create socket");
        return 1;
    }

    // Prepare the sockaddr_in structure
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY; // Listen on all interfaces (including localhost)
    server_addr.sin_port = htons(PORT);

    // 2. Bind
    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("[Server] Bind failed");
        close(server_fd);
        return 1;
    }
    printf("[Server] Bind done on port %d\n", PORT);

    // 3. Listen
    listen(server_fd, LISTEN_BACKLOG);
    printf("[Server] Waiting for incoming connections...\n");

    // 4. Accept and Handle Connections
    while ((client_sock = accept(server_fd, (struct sockaddr *)&client_addr, &client_addr_len))) {
        if (client_sock < 0) {
            perror("[Server] Accept failed");
            continue;
        }

        pthread_t sniffer_thread;
        new_sock = malloc(sizeof(int)); // Allocate memory for socket descriptor to pass to thread
        if (new_sock == NULL) {
            perror("[Server] Malloc failed");
            close(client_sock);
            continue;
        }
        *new_sock = client_sock;

        // Create a new thread for the client
        if (pthread_create(&sniffer_thread, NULL, handle_client, (void*)new_sock) < 0) {
            perror("[Server] Could not create thread");
            free(new_sock);
            close(client_sock);
            continue;
        }

        // Detach thread so resources are released automatically when it finishes
        pthread_detach(sniffer_thread);
    }

    if (client_sock < 0) {
        perror("[Server] Accept failed");
        return 1;
    }

    close(server_fd);
    return 0;
}

