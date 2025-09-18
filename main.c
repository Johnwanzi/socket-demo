#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Declare external functions
extern int start_server();
extern int start_client();

void print_usage(const char* program_name) {
    printf("Usage:\n");
    printf("  %s server    - Start server mode\n", program_name);
    printf("  %s client    - Start client mode\n", program_name);
    printf("\n");
    printf("Examples:\n");
    printf("  Terminal 1: %s server\n", program_name);
    printf("  Terminal 2: %s client\n", program_name);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Error: Incorrect number of arguments\n\n");
        print_usage(argv[0]);
        return 1;
    }

    if (strcmp(argv[1], "server") == 0) {
        printf("Starting server mode...\n");
        return start_server();
    } else if (strcmp(argv[1], "client") == 0) {
        printf("Starting client mode...\n");
        return start_client();
    } else {
        printf("Error: Unknown argument '%s'\n\n", argv[1]);
        print_usage(argv[0]);
        return 1;
    }
}
