/*
 * LESSON 2: TCP Server - The Complete Flow
 * 
 * Server steps:
 * 1. socket()  - Create socket
 * 2. bind()    - Bind to address and port
 * 3. listen()  - Mark socket as accepting connections
 * 4. accept()  - Wait for client (BLOCKS until connection!)
 * 5. read/write - Communicate with client
 * 6. close()   - Close connection
 * 
 * This is a SIMPLE server - handles ONE client at a time.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT 8080
#define BUFFER_SIZE 1024

int main(void) {
    printf("=== Simple TCP Server ===\n\n");
    
    /* STEP 1: Create socket */
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("socket");
        return 1;
    }
    printf("1. Socket created (FD=%d)\n", server_fd);
    
    /* Allow address reuse (prevents "Address already in use" error) */
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    /* STEP 2: Bind to address */
    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_addr.s_addr = INADDR_ANY,
        .sin_port = htons(PORT)
    };
    
    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("bind");
        close(server_fd);
        return 1;
    }
    printf("2. Bound to port %d\n", PORT);
    
    /* STEP 3: Listen for connections */
    if (listen(server_fd, 5) == -1) {  /* 5 = backlog queue size */
        perror("listen");
        close(server_fd);
        return 1;
    }
    printf("3. Listening for connections...\n\n");
    
    printf("═══════════════════════════════════════════\n");
    printf("Server ready! Connect with:\n");
    printf("  nc 127.0.0.1 %d\n", PORT);
    printf("  OR telnet 127.0.0.1 %d\n", PORT);
    printf("═══════════════════════════════════════════\n\n");
    
    /* STEP 4: Accept connection */
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    
    printf("Waiting for client...\n");
    
    int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
    if (client_fd == -1) {
        perror("accept");
        close(server_fd);
        return 1;
    }
    
    /* Get client info */
    char client_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, INET_ADDRSTRLEN);
    int client_port = ntohs(client_addr.sin_port);
    
    printf("4. Client connected from %s:%d (FD=%d)\n\n", client_ip, client_port, client_fd);
    
    /* Send welcome message */
    const char *welcome = "Welcome to the server! Type messages (Ctrl+C to quit)\n";
    write(client_fd, welcome, strlen(welcome));
    
    /* STEP 5: Echo loop */
    char buffer[BUFFER_SIZE];
    
    while (1) {
        ssize_t bytes = read(client_fd, buffer, sizeof(buffer) - 1);
        
        if (bytes <= 0) {
            printf("Client disconnected.\n");
            break;
        }
        
        buffer[bytes] = '\0';
        printf("Received: %s", buffer);
        
        /* Echo back with prefix */
        char response[BUFFER_SIZE + 10];
        snprintf(response, sizeof(response), "Echo: %s", buffer);
        write(client_fd, response, strlen(response));
    }
    
    /* STEP 6: Close connections */
    close(client_fd);
    close(server_fd);
    printf("\n✅ Server shut down.\n");
    
    return 0;
}
