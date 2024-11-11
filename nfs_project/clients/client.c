#include "client.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define BUFFER_SIZE 256

void connect_to_server(const char *ip, int port, int *sock) {
    struct sockaddr_in serv_addr;

    if ((*sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Socket creation error");
        exit(EXIT_FAILURE);
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);
    printf("PLEASE CHECK STUFF\n");
    if (inet_pton(AF_INET, ip, &serv_addr.sin_addr) <= 0) {
        perror("Invalid address/ Address not supported");
        exit(EXIT_FAILURE);
    }

    if (connect(*sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Connection failed");
        exit(EXIT_FAILURE);
    }
    //const char *initial_message = "CLIENT\n";
    //send(*sock, initial_message, strlen(initial_message), 0);
}

void read_file(int sock, const char *file_path) {
    char request[BUFFER_SIZE];
    snprintf(request, sizeof(request), "READ %s", file_path);
    printf("commadn sent to ns is %s\n",request);
    send(sock, request, strlen(request), 0);

    FILEINFO  file_info;
     int bytes_received;
     read(sock, &file_info, sizeof(file_info));
    // while ((bytes_received = recv(sock, response, sizeof(response), 0)) > 0) {
    //     response[bytes_received] = '\0';
    //     //printf("%s", response);
    // }
    printf("File Info: %s%s%d\n", file_info.file_path,file_info.ip,file_info.port_client);
}

void write_file(int sock, const char *file_path, const char *data) {
    char request[BUFFER_SIZE];
    snprintf(request, sizeof(request), "WRITE %s", file_path);
    send(sock, request, strlen(request), 0);
    send(sock, data, strlen(data), 0);
}

void get_file_info(int sock, const char *file_path) {
    char request[BUFFER_SIZE];
    snprintf(request, sizeof(request), "INFO %s", file_path);
    send(sock, request, strlen(request), 0);

    char response[BUFFER_SIZE];
    int bytes_received = recv(sock, response, sizeof(response), 0);
    if (bytes_received > 0) {
        response[bytes_received] = '\0';
        printf("Response from NS: %s\n", response);

        // Assuming response contains IP and Port of SS
        char ss_ip[BUFFER_SIZE];
        int ss_port;
        sscanf(response, "IP: %s Port: %d", ss_ip, &ss_port);

        close(sock);
        connect_to_server(ss_ip, ss_port, &sock);

        send(sock, request, strlen(request), 0);
        bytes_received = recv(sock, response, sizeof(response), 0);
        if (bytes_received > 0) {
            response[bytes_received] = '\0';
            printf("File Info: %s\n", response);
        }
    }
}

void stream_audio_file(int sock, const char *file_path) {
    char request[BUFFER_SIZE];
    snprintf(request, sizeof(request), "STREAM %s", file_path);
    send(sock, request, strlen(request), 0);

    char response[BUFFER_SIZE];
    int bytes_received;
    while ((bytes_received = recv(sock, response, sizeof(response), 0)) > 0) {
        response[bytes_received] = '\0';
        printf("%s", response);
    }
}

void create_file(int sock, const char *file_path, const char *file_name) {
    char request[BUFFER_SIZE];
    snprintf(request, sizeof(request), "CREATE %s %s", file_path, file_name);
    send(sock, request, strlen(request), 0);

    char response[BUFFER_SIZE];
    int bytes_received = recv(sock, response, sizeof(response), 0);
    if (bytes_received > 0) {
        response[bytes_received] = '\0';
        printf("Response from NS: %s\n", response);
    }
}

void copy_file(int sock, const char *source_path, const char *dest_path) {
    char request[BUFFER_SIZE];
    snprintf(request, sizeof(request), "COPY %s %s", source_path, dest_path);
    send(sock, request, strlen(request), 0);

    char response[BUFFER_SIZE];
    int bytes_received = recv(sock, response, sizeof(response), 0);
    if (bytes_received > 0) {
        response[bytes_received] = '\0';
        printf("Response from NS: %s\n", response);
    }
}
int print_usage(char *program_name) {
    printf("Usage: %s <ns_ip> <ns_port> <command> [args]\n", program_name);
    printf("Commands:\n");
    printf("  read <file_path>\n");
    printf("  write <file_path> <data>\n");
    printf("  info <file_path>\n");
    printf("  stream <file_path>\n");
    printf("  create <file_path> <file_name>\n");
    printf("  copy <source_path> <dest_path>\n");
}


int main(int argc, char *argv[]) {
    if (argc < 3) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    const char *ns_ip = argv[1];
    int ns_port = atoi(argv[2]);
    char command[BUFFER_SIZE];

    int sock;
    printf("Connecting to Naming Server\n");
    connect_to_server(ns_ip, ns_port, &sock);
    printf("Connected to Naming Server\n");
    while(1){
        printf("Enter command: ");
        if (fgets(command, sizeof(command), stdin) != NULL) {
            command[strcspn(command, "\n")] = '\0'; // Remove newline character
        }
        printf("command is %s\n",command);
        if (strncmp(command, "read",4) == 0) {
            char *token = strtok(command, " ");
            char *args[BUFFER_SIZE];
            int i = 0;

            while (token != NULL) {
                args[i++] = token;
                token = strtok(NULL, " ");
            }
            args[i] = NULL;
            printf("%d\n\n",i);
            if (i != 2) {
                print_usage(argv[0]);
                return EXIT_FAILURE;
            }
            const char *file_path = args[1];
            read_file(sock, file_path);
        } else if (strcmp(command, "write") == 0) {
            

            const char *file_path = argv[4];
            const char *data = argv[5];
            write_file(sock, file_path, data);
        } else if (strcmp(command, "info") == 0) {
            if (argc != 5) {
                print_usage(argv[0]);
                return EXIT_FAILURE;
            }
            const char *file_path = argv[4];
            get_file_info(sock, file_path);
        } else if (strcmp(command, "stream") == 0) {
            if (argc != 5) {
                print_usage(argv[0]);
                return EXIT_FAILURE;
            }
            const char *file_path = argv[4];
            stream_audio_file(sock, file_path);
        } else if (strcmp(command, "create") == 0) {
            if (argc != 6) {
                print_usage(argv[0]);
                return EXIT_FAILURE;
            }
            const char *file_path = argv[4];
            const char *file_name = argv[5];
            create_file(sock, file_path, file_name);
        } else if (strcmp(command, "copy") == 0) {
            if (argc != 6) {
                print_usage(argv[0]);
                return EXIT_FAILURE;
            }
            const char *source_path = argv[4];
            const char *dest_path = argv[5];
            copy_file(sock, source_path, dest_path);
        } else {
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }
    }
    close(sock);
    return EXIT_SUCCESS;
}