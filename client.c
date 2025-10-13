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
#include "protocol.h"
#include "proto_config.h"

#define PORT 8080
#define BUFFER_SIZE 4096

const char *test_str = "123456789123456789123456789123456789123456789123456789123456789123456789123456789123456789123456789123456789123456789123456789123456789123456789";

static uint8_t socket_client_recv_buf[4096];

// Global variables for inter-thread communication
int server_socket = 0;
int client_running = 1;

static pthread_mutex_t client_send_mutex = PTHREAD_MUTEX_INITIALIZER;

int socket_client_send(uint8_t *data, uint16_t len)
{
    pthread_mutex_lock(&client_send_mutex);
    int result = send(server_socket, data, len, 0);
    pthread_mutex_unlock(&client_send_mutex);
    return result;
}

int socket_client_recv_handler(uint8_t *data, uint16_t len, uint8_t packet_src)
{
    printf("Received message from server: %.*s\n", len, data);
    return 0;
}

static proto_channel_t g_socket_chan = {
    .name = "socket-client",
    .chan_id = CHANNEL_SOCKET,
    .fifo_buf = socket_client_recv_buf,
    .fifo_size = sizeof(socket_client_recv_buf),
    .send_cb = socket_client_send,
    .cmd_handler = socket_client_recv_handler
};

void* client_proto_recv_messages(void* arg) 
{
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

        proto_chan_recv(CHANNEL_SOCKET, (const uint8_t*)buffer, valread);
        proto_data_unpack();
    }
    
    return NULL;
}

void client_proto_init(void)
{
    PROTO_CHANNEL_LIST_DEFINE(socket_list, g_socket_chan);
    proto_channel_register(&socket_list);
}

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
        
        // Check if it's a proto command
        if (strcmp(message, "proto") == 0) {
            printf("Sending test_str using proto_send...\n");
            
            // Initialize protocol if not already done
            static int proto_initialized = 0;
            if (!proto_initialized) {
                printf("Calling client_proto_init()...\n");
                client_proto_init();
                printf("Protocol initialized.\n");
                proto_initialized = 1;
            }
            
            printf("Calling proto_send() with test_str length: %lu\n", strlen(test_str));
            int result = proto_send((uint8_t*)test_str, strlen(test_str), 0);
            printf("proto_send() returned: %d\n", result);
            if (result == 0) {
                printf("Proto message sent successfully!\n");
            } else {
                printf("Failed to send proto message, error: %d\n", result);
            }
        }
        // Send regular message to server
        else if (strlen(message) > 0) {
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
    #if defined(TEST_ECHO)
    if (pthread_create(&receive_thread, NULL, client_receive_messages, NULL) != 0) {
        perror("Failed to create receive thread");
        return -1;
    }
    #else
    if (pthread_create(&receive_thread, NULL, client_proto_recv_messages, NULL) != 0) {
        perror("Failed to create receive thread");
        return -1;
    }
    #endif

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
