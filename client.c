#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>

#define PORT 8080
#define BUFFER_SIZE 1024

// Global variables for inter-thread communication
int server_socket = 0;
int client_running = 1;

// Thread function for receiving server messages
void* client_receive_messages(void* arg) {
    (void)arg; // Avoid unused parameter warning
    char buffer[BUFFER_SIZE];
    
    while (client_running) {
        memset(buffer, 0, BUFFER_SIZE);
        
        int valread = read(server_socket, buffer, BUFFER_SIZE);
        if (valread <= 0) {
            printf("\nServer disconnected\n");
            client_running = 0;
            break;
        }
        
        printf("\nReceived server message: %s\n", buffer);
        
        // Check if it's a quit command
        if (strcmp(buffer, "quit") == 0) {
            printf("Server requested exit\n");
            client_running = 0;
            fflush(stdout);
            break;
        }
        
        printf("Client> ");
        fflush(stdout);
    }
    
    return NULL;
}

// Thread function for sending messages to server
void* client_send_messages(void* arg) {
    (void)arg; // Avoid unused parameter warning
    char message[BUFFER_SIZE];
    
    printf("Client> ");
    fflush(stdout);
    
    while (client_running) {
        if (fgets(message, sizeof(message), stdin) == NULL) {
            break;
        }
        
        if (!client_running) break;
        
        // Remove newline character
        message[strcspn(message, "\n")] = 0;
        
        // Check if it's a quit command
        if (strcmp(message, "quit") == 0) {
            printf("Client initiated exit\n");
            client_running = 0;
            send(server_socket, message, strlen(message), 0);
            fflush(stdout);
            break;
        }
        
        // Send message to server
        if (strlen(message) > 0) {
            send(server_socket, message, strlen(message), 0);
        }
        
        if (client_running) {
            printf("Client> ");
            fflush(stdout);
        }
    }
    
    return NULL;
}

int start_client() {
    int sock = 0;
    struct sockaddr_in serv_addr;
    pthread_t receive_thread, send_thread;

    // Create socket
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        printf("Socket creation failed\n");
        return -1;
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);

    // Convert IPv4 address
    if (inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr) <= 0) {
        printf("Invalid address/Address not supported\n");
        return -1;
    }

    // Connect to server
    printf("Connecting to server...\n");
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        printf("Connection failed\n");
        return -1;
    }

    server_socket = sock;
    printf("Successfully connected to server!\n");
    printf("Bidirectional messaging enabled (type 'quit' to exit):\n");

    // Create receive and send threads
    if (pthread_create(&receive_thread, NULL, client_receive_messages, NULL) != 0) {
        perror("Failed to create receive thread");
        return -1;
    }

    if (pthread_create(&send_thread, NULL, client_send_messages, NULL) != 0) {
        perror("Failed to create send thread");
        return -1;
    }

    // Wait for threads to end
    pthread_join(receive_thread, NULL);
    pthread_join(send_thread, NULL);

    // Close connection
    close(sock);
    printf("\nClient has exited, returning to terminal\n");
    return 0;
}
