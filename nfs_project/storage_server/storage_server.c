#include "storage_server.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

void start_storage_server(const char *nm_ip, int nm_port, int client_port) {
    int sock = 0;
    struct sockaddr_in serv_addr;
    StorageServerInfo ss_info;

    // Set server information
    strncpy(ss_info.ip, nm_ip, INET_ADDRSTRLEN);
    ss_info.port_nm = nm_port;
    ss_info.port_client = client_port;

    // Set accessible paths (this could be input from the user)
    strncpy(ss_info.accessible_paths, "/path/to/data1,/path/to/data2", BUFFER_SIZE);

    // Create socket
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        printf("\n Socket creation error \n");
        return;
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(nm_port);

    // Convert IPv4 and IPv6 addresses from text to binary form
    if (inet_pton(AF_INET, nm_ip, &serv_addr.sin_addr) <= 0) {
        printf("\nInvalid address/ Address not supported \n");
        return;
    }

    // Connect to Naming Server
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        printf("\nConnection to Naming Server failed \n");
        return;
    }

    // Send storage server information to the Naming Server
    send(sock, &ss_info, sizeof(ss_info), 0);
    printf("Storage Server registered with Naming Server at %s:%d\n", nm_ip, nm_port);

    close(sock);
}

int main(int argc, char const *argv[]) {
    if (argc < 4) {
        fprintf(stderr, "Usage: %s <NM_IP> <NM_PORT> <CLIENT_PORT>\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *nm_ip = argv[1];
    int nm_port = atoi(argv[2]);
    int client_port = atoi(argv[3]);

    start_storage_server(nm_ip, nm_port, client_port);
    return 0;
}

