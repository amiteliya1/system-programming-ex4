/*
 * Client.c
 * 
 * Description: 
 * A Multi-threaded Client to simulate load on the Echo Server.
 * - Creates 5 concurrent threads.
 * - Each thread connects to the server at 127.0.0.1.
 * - Sends a lowercase string.
 * - Receives the uppercase response.
 * - Prints the result.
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
#include <arpa/inet.h>

#define PORT 8080
#define SERVER_IP "127.0.0.1"
#define NUM_THREADS 5
#define BUFFER_SIZE 4096

/**
 * Function: client_task
 * ---------------------
 * The task performed by each thread.
 * 
 * thread_id: A pointer to the integer ID of the thread (for display purposes).
 */
void *client_task(void *thread_id) {
    long tid = (long)thread_id;
    int sock = 0;
    struct sockaddr_in serv_addr;
    char *hello = "hello world from client thread";
    char buffer[BUFFER_SIZE] = {0};
    char message[BUFFER_SIZE];

    // Format the message with the thread ID
    snprintf(message, sizeof(message), "%s %ld", hello, tid);

    // 1. Create Socket
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        printf("[Client %ld] Socket creation error\n", tid);
        return NULL;
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);

    // Convert IPv4 and IPv6 addresses from text to binary form
    if (inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr) <= 0) {
        printf("[Client %ld] Invalid address/ Address not supported\n", tid);
        close(sock);
        return NULL;
    }

    // 2. Connect
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        printf("[Client %ld] Connection Failed\n", tid);
        close(sock);
        return NULL;
    }

    // 3. Send Data
    send(sock, message, strlen(message), 0);
    printf("[Client %ld] Sent: %s\n", tid, message);

    // 4. Receive Data
    int valread = read(sock, buffer, BUFFER_SIZE);
    if (valread > 0) {
        printf("[Client %ld] Received: %s\n", tid, buffer);
    } else {
        printf("[Client %ld] Server disconnected or error\n", tid);
    }

    // 5. Close Connection
    close(sock);
    return NULL;
}

int main() {
    pthread_t threads[NUM_THREADS];
    int rc;
    long t;

    printf("[Main] Starting %d client threads...\n", NUM_THREADS);

    // Create threads
    for (t = 0; t < NUM_THREADS; t++) {
        rc = pthread_create(&threads[t], NULL, client_task, (void *)t);
        if (rc) {
            printf("Error:unable to create thread, %d\n", rc);
            exit(-1);
        }
    }

    // Wait for all threads to complete
    for (t = 0; t < NUM_THREADS; t++) {
        pthread_join(threads[t], NULL);
    }

    printf("[Main] All client threads finished.\n");
    return 0;
}

