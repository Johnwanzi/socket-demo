#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <fcntl.h>
#include <errno.h>

#define PORT 8080
#define BUFFER_SIZE 1024

// Global variables for inter-thread communication
int client_socket = 0;
int server_running = 1;

// Thread function for receiving client messages
void* server_receive_messages(void* arg) {
    (void)arg; // Avoid unused parameter warning
    char buffer[BUFFER_SIZE];
    
    while (server_running) {
        memset(buffer, 0, BUFFER_SIZE);
        
        int valread = read(client_socket, buffer, BUFFER_SIZE);
        if (valread <= 0) {
            printf("\nClient disconnected\n");
            server_running = 0;
            break;
        }
        
        printf("\nReceived client message: %s\n", buffer);
        
        // Check if it's a quit command
        if (strcmp(buffer, "quit") == 0) {
            printf("Received quit command, closing connection\n");
            server_running = 0;
            fflush(stdout);
            break;
        }
        
        printf("Server> ");
        fflush(stdout);
    }
    
    return NULL;
}

// Thread function for sending messages to client
void* server_send_messages(void* arg) {
    (void)arg; // Avoid unused parameter warning
    char message[BUFFER_SIZE];
    
    // Check if stdin is available (not running in background)
    if (isatty(STDIN_FILENO)) {
        // Set stdin to non-blocking mode
        int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
        fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK);
        
        printf("Server> ");
        fflush(stdout);
        
        while (server_running) {
            if (fgets(message, sizeof(message), stdin) != NULL) {
                // Remove newline character
                message[strcspn(message, "\n")] = 0;
                
                // Check if it's a quit command
                if (strcmp(message, "quit") == 0) {
                    printf("Disconnecting current client connection\n");
                    server_running = 0;
                    send(client_socket, message, strlen(message), 0);
                    fflush(stdout);
                    break;
                }
                
                // Send message to client
                if (strlen(message) > 0) {
                    send(client_socket, message, strlen(message), 0);
                }
                
                if (server_running) {
                    printf("Server> ");
                    fflush(stdout);
                }
            } else {
                // No input, sleep briefly
                usleep(100000); // 100ms
            }
        }
        
        // Restore stdin to blocking mode
        fcntl(STDIN_FILENO, F_SETFL, flags);
    } else {
        // If running in background, just wait for receive thread to end
        while (server_running) {
            sleep(1);
        }
    }
    
    return NULL;
}

int start_server() {
    int server_fd, new_socket;
    struct sockaddr_in address;
    int opt = 1;
    int addrlen = sizeof(address);

    // Create socket file descriptor
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    // Set socket options, allow address reuse
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT,
                   &opt, sizeof(opt))) {
        perror("setsockopt");
        exit(EXIT_FAILURE);
    }

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    // Bind socket to port
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }

    // Start listening for connections
    if (listen(server_fd, 3) < 0) {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    printf("Server started successfully, listening on port %d\n", PORT);
    printf("Server supports multiple client connections, press Ctrl+C to exit server\n");
    
    // Connection handling loop
    while (1) {
        printf("Waiting for client connection...\n");
        
        // Accept connection
        if ((new_socket = accept(server_fd, (struct sockaddr *)&address,
                               (socklen_t*)&addrlen)) < 0) {
            perror("accept");
            continue;  // Continue waiting for next connection
        }

        client_socket = new_socket;
        server_running = 1;  // Reset running status
        
        printf("Client connected successfully!\n");
        printf("Bidirectional messaging enabled (type 'quit' to disconnect current connection):\n");

        // Create receive and send threads
        pthread_t receive_thread, send_thread;
        
        if (pthread_create(&receive_thread, NULL, server_receive_messages, NULL) != 0) {
            perror("Failed to create receive thread");
            close(new_socket);
            continue;
        }

        if (pthread_create(&send_thread, NULL, server_send_messages, NULL) != 0) {
            perror("Failed to create send thread");
            pthread_cancel(receive_thread);
            close(new_socket);
            continue;
        }

        // Wait for threads to end
        pthread_join(receive_thread, NULL);
        pthread_join(send_thread, NULL);

        // Close current client connection
        close(new_socket);
        printf("Client connection disconnected\n");
        printf("Server continues waiting for new client connections...\n");
        
        // Continue loop, wait for next client connection
    }

    // Close server socket (actually won't reach here unless interrupted by Ctrl+C)
    close(server_fd);
    
    printf("\nServer has exited, returning to terminal\n");
    return 0;
}
