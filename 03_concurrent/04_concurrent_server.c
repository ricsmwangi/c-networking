/*
 * LESSON 4: Concurrent Server with fork()
 * 
 * Problem with simple server: Only ONE client at a time!
 * 
 * Solution: fork() a new process for each client.
 * 
 * Pattern:
 * 1. Parent loops on accept()
 * 2. For each new client, fork() child
 * 3. Child handles client, parent continues accepting
 * 4. Child exits when client disconnects
 * 
 * This is how real servers work (Apache, nginx with fork mode)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT 8080
#define BUFFER_SIZE 1024

/* Reap zombie children */
void handle_sigchld(int sig) {
    (void)sig;
    while (waitpid(-1, NULL, WNOHANG) > 0);
}

/* Handle a single client */
void handle_client(int client_fd, const char *client_ip) {
    char buffer[BUFFER_SIZE];
    
    printf("  [Child %d] Handling client from %s\n", getpid(), client_ip);
    
    /* Send welcome */
    char welcome[100];
    snprintf(welcome, sizeof(welcome), 
             "Welcome! You are connected to child process %d\n", getpid());
    write(client_fd, welcome, strlen(welcome));
    
    /* Echo loop */
    while (1) {
        ssize_t bytes = read(client_fd, buffer, sizeof(buffer) - 1);
        
        if (bytes <= 0) {
            printf("  [Child %d] Client disconnected\n", getpid());
            break;
        }
        
        buffer[bytes] = '\0';
        printf("  [Child %d] Received: %s", getpid(), buffer);
        
        /* Echo back */
        char response[BUFFER_SIZE + 50];
        snprintf(response, sizeof(response), "[PID %d] Echo: %s", getpid(), buffer);
        write(client_fd, response, strlen(response));
    }
    
    close(client_fd);
}

int main(void) {
    printf("=== Concurrent TCP Server (fork per client) ===\n\n");
    
    /* Handle zombie children */
    signal(SIGCHLD, handle_sigchld);
    
    /* Create socket */
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("socket");
        return 1;
    }
    
    /* Allow address reuse */
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    /* Bind */
    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_addr.s_addr = INADDR_ANY,
        .sin_port = htons(PORT)
    };
    
    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("bind");
        return 1;
    }
    
    /* Listen */
    if (listen(server_fd, 10) == -1) {
        perror("listen");
        return 1;
    }
    
    printf("Server listening on port %d (PID %d)\n", PORT, getpid());
    printf("═══════════════════════════════════════════\n");
    printf("Connect multiple clients with:\n");
    printf("  nc 127.0.0.1 %d\n", PORT);
    printf("Each client gets its own child process!\n");
    printf("═══════════════════════════════════════════\n\n");
    
    /* Main accept loop */
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        
        int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        if (client_fd == -1) {
            perror("accept");
            continue;
        }
        
        /* Get client info */
        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, INET_ADDRSTRLEN);
        
        printf("[Parent %d] New connection from %s\n", getpid(), client_ip);
        
        /* Fork child to handle client */
        pid_t pid = fork();
        
        if (pid == -1) {
            perror("fork");
            close(client_fd);
            continue;
        }
        
        if (pid == 0) {
            /* Child process */
            close(server_fd);  /* Child doesn't need listening socket */
            handle_client(client_fd, client_ip);
            _exit(0);
        }
        
        /* Parent process */
        close(client_fd);  /* Parent doesn't need client socket */
        printf("[Parent %d] Forked child %d for client\n\n", getpid(), pid);
    }
    
    close(server_fd);
    return 0;
}
