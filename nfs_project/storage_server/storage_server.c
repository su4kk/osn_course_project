#include "storage_server.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdint.h>
#include <pthread.h>

#include "storage_server.h"
#include <sys/socket.h>
#include <sys/stat.h>
#include <fcntl.h>
#include "file_manager.c"
#include "../common/utils.h"

#define BUFFER_SIZE 256
#define MAX_PATHS 100

// Array to store accessible file paths
char accessible_paths[MAX_PATHS][BUFFER_SIZE];
char CHARBUF[BUFFER_SIZE];
int num_paths = 0;

// Function declarations
void handle_create(int nm_sock,  char *path1, char *path2);
void handle_delete(int client_sock, const char *path);
void handle_copy(int client_sock, const char *source_path, const char *dest_path);
void process_nm_request(int nm_sock);
void read_paths_from_input();


// Function to get the local IP address
char* get_local_ip_address() {
    static char ip_address[INET_ADDRSTRLEN];
    int sock;
    struct sockaddr_in local_address;
    socklen_t address_length = sizeof(local_address);

    // Create a socket
    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == -1) {
        perror("Socket creation failed");
        return NULL;
    }

    // Connect to an external IP address (doesn't actually send data)
    const char* google_dns = "8.8.8.8";  // Google's public DNS IP
    int port = 80;
    local_address.sin_family = AF_INET;
    local_address.sin_addr.s_addr = inet_addr(google_dns);
    local_address.sin_port = htons(port);

    if (connect(sock, (struct sockaddr*)&local_address, sizeof(local_address)) == -1) {
        perror("Connection failed");
        close(sock);
        return NULL;
    }

    // Get the local IP address
    if (getsockname(sock, (struct sockaddr*)&local_address, &address_length) == -1) {
        perror("getsockname failed");
        close(sock);
        return NULL;
    }

    // Convert IP to readable format
    inet_ntop(AF_INET, &local_address.sin_addr, ip_address, sizeof(ip_address));

    close(sock);
    return ip_address;
}

// Start the storage server and register with Naming Server
void start_storage_server(void* params) {
    ServerParams *server_params = (ServerParams *)params;
    const char *nm_ip = server_params->nm_ip;
    int nm_port = server_params->nm_port;
    int client_port = server_params->client_port;
    int nm_port_to_recieve = server_params->nm_port_to_recieve;
    int nm_sock;
    struct sockaddr_in serv_addr;
    StorageServerInfo ss_info;

    // Set server information
    // char ip_address[INET_ADDRSTRLEN];
    // // Get the current IP address
    // struct sockaddr_in sa;
    // socklen_t len = sizeof(sa);
    // if (getsockname(nm_sock, (struct sockaddr *)&sa, &len) == -1) {
    //     perror("getsockname");
    //     return;
    // }
    // inet_ntop(AF_INET, &sa.sin_addr, ip_address, sizeof(ip_address));
    // //strncpy(ip_address, nm_ip, INET_ADDRSTRLEN);
    // printf("THE GREAT IP Address: %s\n", ip_address);
    strncpy(ss_info.ip, server_params->ip, INET_ADDRSTRLEN);
    ss_info.port_nm = nm_port_to_recieve;
    ss_info.port_client = client_port;

    // Create comma-separated list of accessible paths
    char paths_list[BUFFER_SIZE * MAX_PATHS] = "";
    //scanf("%d", &num_paths);
    for (int i = 0; i < num_paths; i++) {
        strcat(paths_list, accessible_paths[i]);
        if (i < num_paths - 1) {
            strcat(paths_list, ",");
        }
    }
    strncpy(ss_info.accessible_paths, paths_list, BUFFER_SIZE);

    // Create socket to connect to the Naming Server
    if ((nm_sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Socket creation error");
        return;
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(nm_port);

    if (inet_pton(AF_INET, nm_ip, &serv_addr.sin_addr) <= 0) {
        perror("Invalid address/ Address not supported");
        return;
    }

    if (connect(nm_sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Connection to Naming Server failed");
        return;
    }
    printf("numpaths: %d\n", num_paths);
    // Send storage server information to the Naming Server
    printf("%d client port\n",client_port);
    send(nm_sock, &ss_info, sizeof(ss_info), 0);
    printf("Storage Server registered with Naming Server at %s:%d\n", nm_ip, nm_port);
    char buffer[BUFFER_SIZE];
    read(nm_sock, &buffer, sizeof(buffer)); // size of charbuf
    //  read(nm_sock, &CHARBUF, sizeof(BUFFER_SIZE));
    //  read(nm_sock, &CHARBUF, sizeof(BUFFER_SIZE));
    printf("\n%s\n", buffer);
    //Process requests from the Naming Server in a loop
    while (1) {
        //process_nm_request(nm_sock);
    }

    close(nm_sock);
}


// Read file paths from input and populate accessible_paths array
void read_paths_from_input() {
    char path[BUFFER_SIZE];
    printf("Enter file paths (one per line). Type 'STOP' to finish:\n");

    while (fgets(path, sizeof(path), stdin)) {
        // Remove newline character
        path[strcspn(path, "\n")] = '\0';

        if (strcmp(path, "STOP") == 0) {
            break;
        }
        // Create the file if it doesn't exist
        int fd = open(path, O_CREAT | O_WRONLY, 0666);
        if (fd >= 0) {
            close(fd);
        } else {
            fprintf(stderr, "Failed to create file: %s\n", path);
            continue;
        }
        // Store the path in the accessible_paths array
        if (num_paths < MAX_PATHS) {
            strncpy(accessible_paths[num_paths], path, BUFFER_SIZE);
            num_paths++;
        } else {
            fprintf(stderr, "Maximum number of paths reached!\n");
            break;
        }
    }
}

// Process requests from the Naming Server
// void process_nm_request(int nm_port) {
//     int nm_sock;
//     struct sockaddr_in serv_addr;

//     // Create socket to listen for requests from the Naming Server
//     if ((nm_sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
//         perror("Socket creation error");
//         return;
//     }

//     serv_addr.sin_family = AF_INET;
//     serv_addr.sin_addr.s_addr = INADDR_ANY;
//     serv_addr.sin_port = htons(nm_port);

//     if (bind(nm_sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
//         perror("Bind failed");
//         close(nm_sock);
//         return;
//     }

//     if (listen(nm_sock, 3) < 0) {
//         perror("Listen failed");
//         close(nm_sock);
//         return;
//     }

//     printf("Listening for requests from Naming Server on port %d...\n", nm_port);

//     while (1) {
//         int new_socket;
//         struct sockaddr_in client_addr;
//         socklen_t addr_len = sizeof(client_addr);

//         if ((new_socket = accept(nm_sock, (struct sockaddr *)&client_addr, &addr_len)) < 0) {
//             perror("Accept failed");
//             continue;
//         }

//         char buffer[BUFFER_SIZE];
//         char command[BUFFER_SIZE], arg1[BUFFER_SIZE], arg2[BUFFER_SIZE];
        
//         int bytes_received = recv(new_socket, buffer, sizeof(buffer), 0);
//         if (bytes_received <= 0) {
//             perror("Failed to receive data from Naming Server");
//             close(new_socket);
//             continue;
//         }

//         buffer[bytes_received] = '\0';
//         printf("Received message from Naming Server: %s\n", buffer);
//         sscanf(buffer, "%s %s %s", command, arg1, arg2);

//         if (strcmp(command, "CREATE") == 0) {
//             handle_create(new_socket, arg1, arg2);
//         } else if (strcmp(command, "DELETE") == 0) {
//             handle_delete(new_socket, arg1);
//         } else if (strcmp(command, "COPY") == 0) {
//             handle_copy(new_socket, arg1, arg2);
//         } else {
//             const char *response = "ERROR: Invalid command from Naming Server\n";
//             send(new_socket, response, strlen(response), 0);
//         }

//         close(new_socket);
//     }

//     close(nm_sock);
// }
// Structure to pass arguments to the thread function
typedef struct {
    int socket;
} ThreadArgs;

// Thread function to handle requests from the Naming Server
void* handle_nm_request(void* args) {
    ThreadArgs* thread_args = (ThreadArgs*)args;
    int new_socket = thread_args->socket;
    char buffer[BUFFER_SIZE];
    char command[BUFFER_SIZE], arg1[BUFFER_SIZE], arg2[BUFFER_SIZE];

    int bytes_received = recv(new_socket, buffer, sizeof(buffer), 0);
    if (bytes_received <= 0) {
        perror("Failed to receive data from Naming Server");
        close(new_socket);
        free(thread_args);
        return NULL;
    }

    buffer[bytes_received] = '\0';
    printf("Received message from Naming Server: %s\n", buffer);
    sscanf(buffer, "%s %s %s", command, arg1, arg2);

    if (strcmp(command, "CREATE") == 0) {
        create_file(arg1, arg2,new_socket);
    } else if (strcmp(command, "DELETE") == 0) {
        delete_file_or_directory(arg1,new_socket);
    } else if (strcmp(command, "COPY") == 0) {
        handle_copy(new_socket, arg1, arg2);
    } else {
        const char *response = "ERROR: Invalid command from Naming Server\n";
        send(new_socket, response, strlen(response), 0);
    }

    close(new_socket);
    free(thread_args);
    return NULL;
}

// Process requests from the Naming Server
void process_nm_request(int nm_port) {
    int nm_sock;
    struct sockaddr_in serv_addr;

    // Create socket to listen for requests from the Naming Server
    if ((nm_sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Socket creation error");
        return;
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(nm_port);

    if (bind(nm_sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Bind failed");
        close(nm_sock);
        return;
    }

    if (listen(nm_sock, 3) < 0) {
        perror("Listen failed");
        close(nm_sock);
        return;
    }

    printf("Listening for requests from Naming Server on port %d...\n", nm_port);

    while (1) {
        int new_socket;
        struct sockaddr_in client_addr;
        socklen_t addr_len = sizeof(client_addr);

        if ((new_socket = accept(nm_sock, (struct sockaddr *)&client_addr, &addr_len)) < 0) {
            perror("Accept failed");
            continue;
        }

        // Create a new thread to handle the request
        pthread_t thread_id;
        ThreadArgs* thread_args = malloc(sizeof(ThreadArgs));
        thread_args->socket = new_socket;

        if (pthread_create(&thread_id, NULL, handle_nm_request, thread_args) != 0) {
            perror("Failed to create thread for Naming Server request");
            close(new_socket);
            free(thread_args);
        }

        // Detach the thread to allow it to clean up after itself
        pthread_detach(thread_id);
    }

    close(nm_sock);
}
// Handle "CREATE" command to create a file or directory
void handle_create(int nm_sock,  char *path1, char *path2) {
    char full_path[BUFFER_SIZE];
    snprintf(full_path, sizeof(full_path), "%s/%s", path1, path2);
    printf("Creating file: %s\n", full_path);
    int result;
    
        int file = open(full_path, O_CREAT | O_WRONLY, 0666);
        if (file >= 0) {
            close(file);
            result = 0;
        } else {
            result = -1;
        }
    

    if (result == 0) {
        const char *response = "CREATE: Success\n";
        send(nm_sock, response, strlen(response), 0);
    } else {
        const char *response = "CREATE: Failed\n";
        send(nm_sock, response, strlen(response), 0);
    }
}

// Handle "DELETE" command to delete a file or directory
void handle_delete(int nm_sock, const char *path) {
    int result;
    struct stat path_stat;
    
    if (stat(path, &path_stat) != 0) {
        result = -1; // Path does not exist
    } else if (S_ISDIR(path_stat.st_mode)) {
        result = rmdir(path); // Remove directory
    } else {
        result = unlink(path); // Remove file
    }

    if (result == 0) {
        const char *response = "DELETE: Success\n";
        send(nm_sock, response, strlen(response), 0);
    } else {
        const char *response = "DELETE: Failed\n";
        send(nm_sock, response, strlen(response), 0);
    }
}

// Handle "COPY" command to copy a file or directory
void handle_copy(int nm_sock, const char *source_path, const char *dest_path) {
    FILE *src = fopen(source_path, "rb");
    if (!src) {
        const char *response = "COPY: Source file not found\n";
        send(nm_sock, response, strlen(response), 0);
        return;
    }

    FILE *dest = fopen(dest_path, "wb");
    if (!dest) {
        fclose(src);
        const char *response = "COPY: Unable to create destination file\n";
        send(nm_sock, response, strlen(response), 0);
        return;
    }

    char buffer[BUFFER_SIZE];
    size_t bytes_read;
    while ((bytes_read = fread(buffer, 1, sizeof(buffer), src)) > 0) {
        fwrite(buffer, 1, bytes_read, dest);
    }

    fclose(src);
    fclose(dest);

    const char *response = "COPY: Success\n";
    send(nm_sock, response, strlen(response), 0);
}



// Function to handle client connections
void client_connection(int client_port) {
    int server_fd, new_socket;
    struct sockaddr_in address;
    int opt = 1;
    int addrlen = sizeof(address);

    // Create socket file descriptor
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    // Forcefully attaching socket to the port
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        perror("setsockopt");
        exit(EXIT_FAILURE);
    }

    // Configure address structure
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY; // Accept connections on all interfaces
    address.sin_port = htons(client_port);

    // Bind the socket to the address
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }

    // Start listening for incoming connections
    if (listen(server_fd, MAX_PATHS) < 0) {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    printf("Storage Server is now accepting client connections on port %d...\n", client_port);

    while (1) {
        new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
        if (new_socket < 0) {
            perror("accept");
            continue;
        }

        // Handle client connection in a new thread or process
        // For simplicity, we handle it in the same thread here
        char buffer[BUFFER_SIZE];
        int bytes_read;

        bytes_read = read(new_socket, buffer, sizeof(buffer));
        buffer[bytes_read] = '\0'; // Null-terminate the buffer
        printf("Received message from client: %s\n", buffer);
        // Process client request here
        if(strncmp(buffer, "READ", 4) == 0){
            read_file(buffer+5, new_socket);
        }
        else if(strncmp(buffer, "write", 5) == 0){
            write_file(buffer+6,  new_socket);
        }
        else if(strncmp(buffer, "INFO", 4) == 0){
            get_file_info(buffer+5, new_socket);
        }
        else if(strncmp(buffer, "STREAM", 6) == 0){
            stream_audio_file(buffer+7, new_socket);
        }
        else if(strncmp(buffer, "CREATE", 6) == 0){
            create_file(buffer+7, buffer+7, new_socket);
        }
        else if(strncmp(buffer, "COPY", 4) == 0){
            copy_file(buffer+5, buffer+5, new_socket);
        }
        //read_file(buffer+5, new_socket);
        //printf("Received message from client: %s\n", buffer);
        close(new_socket);
        break; // Exit after handling one client
    }

    close(server_fd);
}
int main(int argc, char const *argv[]) {
    if (argc < 5) {
        fprintf(stderr, "Usage: %s <NM_IP> <NM_PORT_to_connect> <CLIENT_PORT> <NM_PORT_TO_RECEIVE> <\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *nm_ip = argv[1];
    int nm_port = atoi(argv[2]);
    int client_port = atoi(argv[3]);
    int nm_port_receive = atoi(argv[4]);
    // Read file paths from input
    read_paths_from_input();
    char *ip = get_local_ip_address();
    // Create threads for client connection and storage server
    pthread_t client_thread, storage_server_thread, nm_thread;

    ServerParams server_params = {nm_ip, nm_port, client_port,nm_port_receive,ip};

    if (pthread_create(&client_thread, NULL, (void *)client_connection, (void *)(intptr_t)client_port) != 0) {
        perror("Failed to create thread for client connection");
        exit(EXIT_FAILURE);
    }

    if (pthread_create(&storage_server_thread, NULL, (void *)start_storage_server, &server_params) != 0) {
        perror("Failed to create thread for storage server");
        exit(EXIT_FAILURE);
    }

    if (pthread_create(&nm_thread, NULL, (void *)process_nm_request, (void *)(intptr_t)nm_port_receive) != 0) {
        perror("Failed to create thread for naming server request processing");
        exit(EXIT_FAILURE);
    }

    pthread_join(nm_thread, NULL);
    // Wait for threads to finish (they won't in this infinite loop scenario)
    pthread_join(client_thread, NULL);
    pthread_join(storage_server_thread, NULL);

    return 0;
}