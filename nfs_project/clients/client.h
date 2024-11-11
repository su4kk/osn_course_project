#ifndef CLIENT_H
#define CLIENT_H

#include "client.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#define MAX_FILE_PATH_SIZE 256 

#define BUFFER_SIZE 256

void connect_to_server(const char *ip, int port, int *sock);

void read_file(int sock, const char *file_path);

void write_file(int sock, const char *file_path, const char *data);

void get_file_info(int sock, const char *file_path);

void stream_audio_file(int sock, const char *file_path);
void create_file(int sock, const char *file_path, const char *file_name);
void copy_file(int sock, const char *source_path, const char *dest_path);
int print_usage(char *program_name);

typedef struct {
    char ip[INET_ADDRSTRLEN];
    int port_client;
    char file_path[MAX_FILE_PATH_SIZE]; // Simplified for example
} FILEINFO;




#endif // CLIENT_Hs