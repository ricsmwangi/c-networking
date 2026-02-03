/*
 * CONCURRENT SERVER - FORK VERSION
 * 
 * Each client gets its own process.
 * Parent accepts connections, child handles them.
 * 
 * Compile: gcc -o server_fork concurrent_server_fork.c
 * Test with: nc localhost 8080
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>

#define PORT 8080
#define BUFFER_SIZE 1024

void sigchld_handler(int sig) {
    (void)sig;
    while (waitpid(-1, NULL, WNOHANG) > 0);
}

void handle_client(int client_fd, struct sockaddr_in *client_addr) {
    char buffer[BUFFER_SIZE];
    char *client_ip = inet_ntoa(client_addr->sin_addr);
    int client_port = ntohs(client_addr->sin_port);
    
    printf("[Child %d] Handling client %s:%d\n", getpid(), client_ip, client_port);
    
    char welcome[256];
    snprintf(welcome, sizeof(welcome), "Welcome! Connected to process %d\n", getpid());
    send(client_fd, welcome, strlen(welcome), 0);
    
    ssize_t bytes;
    while ((bytes = recv(client_fd, buffer, BUFFER_SIZE - 1, 0)) > 0) {
        buffer[bytes] = '\0';
        buffer[strcspn(buffer, "\n")] = '\0';
        
        printf("[Child %d] Received: %s\n", getpid(), buffer);
        
        if (strcmp(buffer, "quit") == 0) {
            send(client_fd, "Goodbye!\n", 9, 0);
            break;
        }
        
        char response[BUFFER_SIZE];
        snprintf(response, sizeof(response), "[Echo from PID %d]: %s\n", getpid(), buffer);
        send(client_fd, response, strlen(response), 0);
    }
    
    printf("[Child %d] Client disconnected\n", getpid());
    close(client_fd);
}

int main(void) {
    int server_fd, client_fd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    
    printf("=== Fork-Based Concurrent Server ===\n\n");
    
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) { perror("socket"); return 1; }
    
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);
    
    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        perror("bind"); close(server_fd); return 1;
    }
    
    if (listen(server_fd, 10) == -1) {
        perror("listen"); close(server_fd); return 1;
    }
    
    signal(SIGCHLD, sigchld_handler);
    
    printf("Server listening on port %d...\n", PORT);
    printf("Test: nc localhost %d\n\n", PORT);
    
    while (1) {
        client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        if (client_fd == -1) { perror("accept"); continue; }
        
        printf("[Parent] New connection from %s:%d\n", 
               inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
        
        pid_t pid = fork();
        if (pid == -1) { perror("fork"); close(client_fd); continue; }
        
        if (pid == 0) {
            close(server_fd);
            handle_client(client_fd, &client_addr);
            _exit(0);
        } else {
            close(client_fd);
        }
    }
    
    return 0;
}
