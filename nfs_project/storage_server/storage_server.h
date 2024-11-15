#ifndef STORAGE_SERVER_H
#define STORAGE_SERVER_H

#include <arpa/inet.h>




typedef struct {
    const char *nm_ip;
    int nm_port;
    int client_port;
    int nm_port_to_recieve;
    const char *ip;
    const char* homedir;
    int ss_port;
} ServerParams;

void start_storage_server(void* params);

#endif // STORAGE_SERVER_H

