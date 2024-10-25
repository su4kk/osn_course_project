#ifndef STORAGE_SERVER_H
#define STORAGE_SERVER_H

#include <arpa/inet.h>

#define BUFFER_SIZE 256

typedef struct {
    char ip[INET_ADDRSTRLEN];
    int port_nm;
    int port_client;
    char accessible_paths[BUFFER_SIZE]; // Paths that are accessible
} StorageServerInfo;

void start_storage_server(const char *nm_ip, int nm_port, int client_port);

#endif // STORAGE_SERVER_H

