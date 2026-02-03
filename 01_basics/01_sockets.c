/*
 * LESSON 1: Sockets - Network Endpoints
 * 
 * A socket is like a file descriptor for NETWORK communication.
 * Instead of read/write to disk, you read/write over network.
 * 
 * Socket types:
 * - SOCK_STREAM (TCP): Reliable, ordered, connection-based
 * - SOCK_DGRAM (UDP):  Unreliable, unordered, connectionless
 * 
 * We'll focus on TCP (most common for servers).
 * 
 * SYSCALL: socket(domain, type, protocol)
 *   - domain: AF_INET (IPv4), AF_INET6 (IPv6)
 *   - type: SOCK_STREAM (TCP), SOCK_DGRAM (UDP)
 *   - protocol: 0 (auto-select based on type)
 *   - Returns: File descriptor for socket
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

int main(void) {
    printf("=== Understanding Sockets ===\n\n");
    
    /*
     * Create a TCP socket
     * 
     * AF_INET = IPv4
     * SOCK_STREAM = TCP (reliable, ordered)
     * 0 = auto protocol
     */
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    
    if (sock == -1) {
        perror("socket");
        return 1;
    }
    
    printf("Created TCP socket: FD = %d\n\n", sock);
    
    /*
     * struct sockaddr_in - IPv4 address structure
     * 
     * sin_family: Address family (AF_INET)
     * sin_port:   Port number (network byte order!)
     * sin_addr:   IP address
     */
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);  /* htons = host to network short */
    addr.sin_addr.s_addr = INADDR_ANY;  /* 0.0.0.0 = any interface */
    
    printf("Address structure:\n");
    printf("  Family: AF_INET (IPv4)\n");
    printf("  Port:   8080\n");
    printf("  IP:     0.0.0.0 (INADDR_ANY)\n\n");
    
    /*
     * Byte order:
     * - Host order: How YOUR computer stores numbers
     * - Network order: How network transmits (big-endian)
     * 
     * Use htons() for port numbers
     * Use htonl() for IP addresses
     * Use ntohs()/ntohl() for reading from network
     */
    printf("Byte order conversion:\n");
    printf("  Port 8080 in host order:    0x%04x\n", 8080);
    printf("  Port 8080 in network order: 0x%04x\n", htons(8080));
    
    close(sock);
    printf("\nSocket closed.\n");
    
    return 0;
}
