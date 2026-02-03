/*
 * LESSON 3: TCP Client - Connecting to Servers
 * 
 * Client steps:
 * 1. socket()  - Create socket
 * 2. connect() - Connect to server
 * 3. write()   - Send data
 * 4. read()    - Receive response
 * 5. close()   - Close connection
 * 
 * Much simpler than server - no bind, listen, accept!
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define BUFFER_SIZE 1024

int main(int argc, char *argv[]) {
    const char *server_ip = "127.0.0.1";
    int port = 8080;
    
    if (argc >= 2) server_ip = argv[1];
    if (argc >= 3) port = atoi(argv[2]);
    
    printf("=== Simple TCP Client ===\n\n");
    printf("Connecting to %s:%d\n\n", server_ip, port);
    
    /* STEP 1: Create socket */
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) {
        perror("socket");
        return 1;
    }
    printf("1. Socket created (FD=%d)\n", sock);
    
    /* STEP 2: Connect to server */
    struct sockaddr_in server_addr = {
        .sin_family = AF_INET,
        .sin_port = htons(port)
    };
    
    /* Convert IP string to binary */
    if (inet_pton(AF_INET, server_ip, &server_addr.sin_addr) <= 0) {
        fprintf(stderr, "Invalid IP address: %s\n", server_ip);
        close(sock);
        return 1;
    }
    
    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        perror("connect");
        close(sock);
        return 1;
    }
    printf("2. Connected to server!\n\n");
    
    /* Read welcome message from server */
    char buffer[BUFFER_SIZE];
    ssize_t bytes = read(sock, buffer, sizeof(buffer) - 1);
    if (bytes > 0) {
        buffer[bytes] = '\0';
        printf("Server says: %s\n", buffer);
    }
    
    printf("═══════════════════════════════════════════\n");
    printf("Type messages to send (Ctrl+D to quit)\n");
    printf("═══════════════════════════════════════════\n\n");
    
    /* STEP 3 & 4: Interactive send/receive loop */
    while (1) {
        printf("You: ");
        fflush(stdout);
        
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
            printf("\nDisconnecting...\n");
            break;
        }
        
        /* Send to server */
        write(sock, buffer, strlen(buffer));
        
        /* Read response */
        bytes = read(sock, buffer, sizeof(buffer) - 1);
        if (bytes <= 0) {
            printf("Server closed connection.\n");
            break;
        }
        
        buffer[bytes] = '\0';
        printf("Server: %s", buffer);
    }
    
    /* STEP 5: Close */
    close(sock);
    printf("\n✅ Connection closed.\n");
    
    return 0;
}
