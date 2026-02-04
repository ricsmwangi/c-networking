/*building a concurrent server with fork*/

#include<stdio.h>
#include<string.h>
#include<unistd.h>
#include<stdlib.h>
#include<stdarg.h>
#include<signal.h>
#include<time.h>
#include<sys/socket.h>
#include<sys/mman.h>
#include<sys/types.h>
#include<sys/wait.h>
#include<netinet/in.h>
#include<arpa/inet.h>

#define PORT 8080
#define BUFFER_SIZE 1024
#define MAX_CLIENTS 50
#define MAX_USERNAME 32

typedef struct{
    int fd;
    char username[MAX_USERNAME];
    pid_t pid;
    int active;
}Client;

typedef struct{
    Client clients[MAX_CLIENTS];
    int client_count;
}SharedData;

SharedData *shared_data;

void handle_sigchld(int sig){
    (void)sig;
    while(waitpid(-1, NULL, WNOHANG) > 0);
}

ssize_t send_all(int fd, const char *buf, size_t len){
    ssize_t sent = send(fd, buf, len, 0);
    if(sent < 0){
        perror("send");
        return -1;
    }
    return sent;
}

// time stamp logging
void log_msg(const char *format, ...){
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char timestamp[64];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", t);
    printf("[%s]", timestamp);

    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
}



void handle_client(int client_fd, struct sockaddr_in *client_addr){
    char buffer[BUFFER_SIZE];
    char *client_ip = inet_ntoa(client_addr->sin_addr);
    int client_port = ntohs(client_addr  -> sin_port);

    log_msg("[CHILD %d] Handling client %s:%d\n", getpid(), client_ip, client_port);

    char welcome[256];
    snprintf(welcome, sizeof(welcome), 
             "Welcome! connected to process %d\n", getpid());

             
    if(send_all(client_fd, welcome, strlen(welcome)) < 0){
        close(client_fd);
        _exit(0);
    }
    
    ssize_t bytes;

    while ((bytes = recv(client_fd, buffer, BUFFER_SIZE -1, 0)) > 0){

        buffer[bytes]= '\0';
        buffer[strcspn(buffer, "\n")] = '\0';


        log_msg("[CHILD %d] Received: %s\n", getpid(), buffer);
        if(strcmp(buffer, "quit") == 0){
            send_all(client_fd, "Goodbye!\n", 9);
            break;
        }

        
        char *response = "hello there i see you : say what you want!!\n";
        if(send_all(client_fd, response, strlen(response)) < 0){
            break;
        }
    }

    if(bytes < 0){
        perror("recv");
    }


    log_msg("[CHILD %d] Client Disconnected\n", getpid());
    close(client_fd);
}


volatile sig_atomic_t keep_running = 1;
void handle_shutdown (int sig){
    (void)sig;
    keep_running = 0;
}

void handle_sigint(int sig){
    (void)sig;
    keep_running = 0;
}

int main(void){
    

    signal(SIGINT, handle_sigint);
    
    int server_fd, client_fd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);

    // create shared memory
    shared_data = mmap(NULL, sizeof(SharedData), 
                      PROT_READ |  PROT_WRITE,
                      MAP_SHARED |  MAP_ANONYMOUS, -1, 0);

    if(shared_data == MAP_FAILED){
        perror("mmap");
        return 1;
    }
    memset(shared_data, 0, sizeof(SharedData));


    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if(server_fd == -1){perror("socket");return 1;}


    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if(bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1){
        perror("bind");close(server_fd);return 1;
    }

    if(listen(server_fd, 10) == -1){perror("listen");close(server_fd);return 1;}
    

    struct sigaction sa;
    sa.sa_handler = handle_sigchld;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;

    if(sigaction(SIGCHLD, &sa, NULL) == -1){
        perror("sigaction");
        exit(1);
    }

    struct sigaction sa_int;
    sa_int.sa_handler = handle_shutdown;
    sigemptyset(&sa_int.sa_mask);
    sigaction(SIGINT, &sa_int, NULL);
    sigaction(SIGTERM, &sa_int, NULL);


    printf("server listening on port %d\n", PORT);
    printf("test with: nc localhost %d\n", PORT);


    while(keep_running){
        client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        if(client_fd == -1){
            if(!keep_running)break;
            perror("accept");
            continue;
        }

        printf("[Parent %d] New connection from %s/%d\n", getpid(), inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

        pid_t pid = fork();
        if(pid == -1){perror("fork");close(client_fd);continue;}

        if(pid == 0){
            close(server_fd);
            handle_client(client_fd, &client_addr);
            _exit(0);
        }else{close(client_fd);}

    }

    munmap(shared_data, sizeof(SharedData));
    
    printf("\nShutting down server.....\n");
    close(server_fd);
    return 0;
}