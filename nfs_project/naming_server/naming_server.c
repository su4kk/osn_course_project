#include "naming_server.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <stdint.h>
#include <sys/time.h>
//#include "../common/utils.h"
#include <stdbool.h>
#include "naming_utils.c"

static StorageServerInfo storage_servers[MAX_CONNECTIONS];




static int server_count = 0;
static int filecount = 0;

static Trie *file_trie;
//Haandle create command

typedef struct {
    char ip[INET_ADDRSTRLEN];
    int port;
    char ss_ip[INET_ADDRSTRLEN];
    int ss_port;
    char file_path[MAX_FILE_PATH_SIZE];
    int status;
    int active;
} ClientInfo;

static ClientInfo write_clients[MAX_CONNECTIONS];
static int write_client_count = 0;
void handle_command_create(ClientConnection *client_conn, char *command, char *arg1, char *arg2) {
    printf("Processing CREATE command for file: %s\n", arg2);
    FILEINFO *dir_info = find_directory_info(file_trie, arg1);
    if (dir_info == NULL) {
        char *response = "Directory not found\n";
        send(client_conn->socket_fd, response, strlen(response), 0);
        return;
    }
    printf("Directory found at IP: %s, Port: %d\n", dir_info->ip, dir_info->port_client);

    int nm_port = -1;
    for (int i = 0; i < server_count; i++) {
        if ((strcmp(storage_servers[i].ip, dir_info->ip) == 0) && (storage_servers[i].port_client == dir_info->port_client)) {
            nm_port = storage_servers[i].port_nm;
            break;
        }
    }

    if (nm_port == -1) {
        perror("No matching storage server found");
        return;
    }

    int storage_sock;
    struct sockaddr_in storage_addr;
    if ((storage_sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Socket creation error");
        return;
    }

    storage_addr.sin_family = AF_INET;
    storage_addr.sin_port = htons(nm_port);

    if (inet_pton(AF_INET, dir_info->ip, &storage_addr.sin_addr) <= 0) {
        perror("Invalid address/ Address not supported");
        close(storage_sock);
        return;
    }

    if (connect(storage_sock, (struct sockaddr *)&storage_addr, sizeof(storage_addr)) < 0) {
        perror("Connection to storage server failed");
        close(storage_sock);
        return;
    }

    printf("Connected to storage server at IP: %s, Port: %d\n", dir_info->ip, nm_port);
    send(storage_sock, command, strlen(command), 0);

    char storage_response[BUFFER_SIZE];
    int bytes_received = recv(storage_sock, storage_response, sizeof(storage_response), 0);
    if (bytes_received < 0) {
        perror("Failed to receive response from storage server");
        close(storage_sock);
        return;
    }

    storage_response[bytes_received] = '\0';
    printf("Response from storage server: %s\n", storage_response);

    if (strstr(storage_response, "success") != NULL) {
        char full_path[MAX_FILE_PATH_SIZE];
        snprintf(full_path, sizeof(full_path), "%s/%s", arg1, arg2);
        update_file_info_fromdir(file_trie, dir_info, full_path);
    }

    send(client_conn->socket_fd, storage_response, bytes_received, 0);
    close(storage_sock);
}

void handle_command_write(ClientConnection *client_conn, char *command, char *arg1) {
    printf("Processing WRITE command for file: %s\n", command);
    printf("Processing WRITE command for file: %s\n", arg1);
    FILEINFO *file_info = find_file_info(file_trie, arg1);
    if (file_info == NULL) {
        char *response = "File not found\n";
        send(client_conn->socket_fd, response, strlen(response), 0);
        return;
    }
    // Check if the command has --sync at the end
    printf("File found at IP: %s, Port: %d\n", file_info->ip, file_info->port_client);
    send(client_conn->socket_fd, file_info, sizeof(FILEINFO), 0);
    bool has_sync = strstr(command, "--sync") != NULL;

    if (!has_sync) {
        // Append the client to the list of write clients
        if (write_client_count < MAX_CONNECTIONS) {
            strcpy(write_clients[write_client_count].ip, inet_ntoa(client_conn->client_addr.sin_addr));
            write_clients[write_client_count].port = ntohs(client_conn->client_addr.sin_port);
            strcpy(write_clients[write_client_count].ss_ip, file_info->ip);
            write_clients[write_client_count].ss_port = file_info->port_client;
            strcpy(write_clients[write_client_count].file_path, arg1);
            write_clients[write_client_count].status = 0;
            write_clients[write_client_count].active = 1;
            write_client_count++;
            while(1){
                if(write_clients[write_client_count-1].status == 1 || write_clients[write_client_count-1].status == 2){
                    if (write_clients[write_client_count-1].status == 2){
                        char *response = "Write failed\n";
                        send(client_conn->socket_fd, response, strlen(response), 0);
                    }
                    else{
                    char *response = "Write completed\n";
                    send(client_conn->socket_fd, response, strlen(response), 0);
                    write_clients[write_client_count-1].active = 0;
                    break;
                }
            }
            
        } 
       
    }
    }
     else {
            printf("Maximum write clients reached.\n");
        }
    
    // Implement the logic to handle WRITE command
}
void handle_command_info(ClientConnection *client_conn, char *arg1) {
    printf("Processing INFO command for file: %s\n", arg1);
    FILEINFO *file_info = find_file_info(file_trie, arg1);
    FILEINFO empty_file_info;

    if (file_info == NULL) {
        memset(&empty_file_info, 0, sizeof(FILEINFO));
        send(client_conn->socket_fd, &empty_file_info, sizeof(FILEINFO), 0);
        return;
    }
    printf("File found at IP: %s, Port: %d\n", file_info->ip, file_info->port_client);
    send(client_conn->socket_fd, file_info, sizeof(FILEINFO), 0);
}

void handle_command_copy(ClientConnection *client_conn, char *arg1, char *arg2) {
    printf("Processing COPY command from %s to %s\n", arg1, arg2);
    FILEINFO *file_info = find_file_info(file_trie, arg1);
    if (file_info == NULL) {
        char *response = "File not found\n";
        send(client_conn->socket_fd, response, strlen(response), 0);
        return;
    }
    printf("File found at IP: %s, Port: %d\n", file_info->ip, file_info->port_client);
    // Implement the logic to handle COPY command
}

void handle_command_delete(ClientConnection *client_conn, char *command, char *arg1) {
    // Check if the path is a file or directory by extension
    bool is_file = strchr(arg1, '.') != NULL;

    if (is_file) {
        // Search for file
        FILEINFO *file_info = find_file_info(file_trie, arg1);
        if (file_info == NULL) {
            char *response = "File not found\n";
            send(client_conn->socket_fd, response, strlen(response), 0);
            return;
        }
        printf("File found at IP: %s, Port: %d\n", file_info->ip, file_info->port_client);

        // Connect to the storage server with the obtained IP and Port
        int nm_port = -1;
        for (int i = 0; i < server_count; i++) {
            if ((strcmp(storage_servers[i].ip, file_info->ip) == 0) && (storage_servers[i].port_client == file_info->port_client)) {
                nm_port = storage_servers[i].port_nm;
                break;
            }
        }

        if (nm_port == -1) {
            perror("No matching storage server found");
            return;
        }

        int storage_sock;
        struct sockaddr_in storage_addr;
        // Create socket
        if ((storage_sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
            perror("Socket creation error");
            return;
        }

        storage_addr.sin_family = AF_INET;
        storage_addr.sin_port = htons(nm_port);

        // Convert IP address from text to binary form
        if (inet_pton(AF_INET, file_info->ip, &storage_addr.sin_addr) <= 0) {
            perror("Invalid address/ Address not supported");
            close(storage_sock);
            return;
        }

        // Connect to the storage server
        if (connect(storage_sock, (struct sockaddr *)&storage_addr, sizeof(storage_addr)) < 0) {
            perror("Connection to storage server failed");
            close(storage_sock);
            return;
        }

        printf("Connected to storage server at IP: %s, Port: %d\n", file_info->ip, nm_port);
        // Send the command to the storage server
        send(storage_sock, command, strlen(command), 0);
        // Receive the response from the storage server
        char storage_response[BUFFER_SIZE];
        int bytes_received = recv(storage_sock, storage_response, sizeof(storage_response), 0);
        if (bytes_received < 0) {
            perror("Failed to receive response from storage server");
            close(storage_sock);
            return;
        }
        storage_response[bytes_received] = '\0'; // Null-terminate the response
        printf("Response from storage server: %s\n", storage_response);
        

        // If deletion was successful, remove the file from the cache
        remove_from_cache(file_info->file_path);
        // If deletion was successful, remove the file from the files trie
        delete_file_info(file_trie, file_info->file_path);

        // Send the response back to the client
        send(client_conn->socket_fd, storage_response, bytes_received, 0);
        close(storage_sock);
    }
}

void handle_command_stream(ClientConnection *client_conn, char *arg1) {
    printf("Processing STREAM command for file: %s\n", arg1);
    FILEINFO *file_info = find_file_info(file_trie, arg1);
    FILEINFO empty_file_info;
    if (file_info == NULL) {
        memset(&empty_file_info, 0, sizeof(FILEINFO));
        printf("%doporordef\n", empty_file_info.port_client);
        empty_file_info.port_client = 0;
        strcpy(empty_file_info.file_path, "File not found");
        send(client_conn->socket_fd, &empty_file_info, sizeof(FILEINFO), 0);
        return;
    }

    printf("File found at IP: %s, Port: %d\n", file_info->ip, file_info->port_client);
    send(client_conn->socket_fd, file_info, sizeof(FILEINFO), 0);
}

void handle_command_read(ClientConnection *client_conn, char *arg1) {
    printf("Processing READ command for file: %s\n", arg1);
    FILEINFO *file_info = find_file_info(file_trie, arg1);
    FILEINFO empty_file_info;
    if (file_info == NULL) {
        char *response = "File not found\n";
        memset(&empty_file_info, 0, sizeof(FILEINFO));
        send(client_conn->socket_fd, &empty_file_info, sizeof(FILEINFO), 0);
        return;
    }

    printf("File found at IP: %s, Port: %d\n", file_info->ip, file_info->port_client);
    send(client_conn->socket_fd, file_info, sizeof(FILEINFO), 0);
}

// Function to process commands from the client
void process_client_command(ClientConnection *client_conn, char *command) {
    char cmd[BUFFER_SIZE], arg1[BUFFER_SIZE], arg2[BUFFER_SIZE];
    sscanf(command, "%s %s %s", cmd, arg1, arg2);
    printf("IN THE FUNCTION !! Command: %s\n", cmd);
    

    printf("strcmp between <%s> and <%s> is %d\n",cmd, "WRITE", strncmp(cmd, "WRITE",5)); // debug line


    if (strcmp(cmd, "READ") == 0) {
        handle_command_read(client_conn, arg1);
    } else if (strncmp(cmd, "write",5) == 0) {
        handle_command_write(client_conn, command, arg1);
    } else if (strcmp(cmd, "INFO") == 0) {
        handle_command_info(client_conn, arg1);
    } else if (strcmp(cmd, "STREAM") == 0) {
        handle_command_stream(client_conn, arg1);
    } else if (strcmp(cmd, "CREATE") == 0) {
        handle_command_create(client_conn, command, arg1, arg2);
    }else if (strcmp(cmd, "COPY") == 0) {
        handle_command_copy(client_conn, arg1, arg2);
    } else if (strcmp(cmd, "DELETE") == 0) {
        handle_command_delete(client_conn, command, arg1);
    }
    else if(strcmp(cmd,"list")==0){
        printf("list command\n");
        list_files(file_trie,client_conn->socket_fd);
        char *response = "STOP\n";
        send(client_conn->socket_fd, response, strlen(response), 0);
    }
}


// Function to handle each storage server connection in a new thread
void *handle_storage_server(void *socket_desc) {
    int sock = *(int *)socket_desc;
    free(socket_desc); // Free dynamically allocated memory
    char buffer100[BUFFER_SIZE];
    int bytes_received = recv(sock, buffer100, sizeof(buffer100) - 1, 0);
    if (bytes_received < 0) {
        perror("Failed to receive message from storage server");
        close(sock);
        return NULL;
    }
    buffer100[bytes_received] = '\0'; // Null-terminate the received string
    printf("Received message from storage server: %s\n", buffer100);
    if (strcmp(buffer100, "REGISTER") == 0) {
        StorageServerInfo ss_info;
        read(sock, &ss_info, sizeof(ss_info));
        int mode = 1;
        // Store storage server info
        for (int i = 0; i < server_count; i++) {
            if (storage_servers[i].is_active == 0 &&
                strcmp(storage_servers[i].ip, ss_info.ip) == 0 &&
                storage_servers[i].port_nm == ss_info.port_nm &&
                storage_servers[i].port_client == ss_info.port_client &&
                storage_servers[i].ss_port == ss_info.ss_port) {
                storage_servers[i].is_active = 1;
                printf("Storage Server Reconnected:\n");
                mode = 0;
                break;
            }
        }
        if(mode == 1){
            if (server_count < MAX_CONNECTIONS) {
                storage_servers[server_count++] = ss_info;
                printf("Storage Server Registered:\n");
                printf("IP: %s\n", ss_info.ip);
                printf("NM Port: %d\n", ss_info.port_nm);
                printf("Client Port: %d\n", ss_info.port_client);
                printf("Accessible Paths: %s\n", ss_info.accessible_paths);
                printf ("Storage Server Port: %d\n", ss_info.ss_port);
                ss_info.is_active=1;
                // Tokenize accessible paths using comma as delimiter
                char *token = strtok(ss_info.accessible_paths, ",");
                while (token != NULL) {
                    //update_file_info(files, &filecount, &ss_info, token);
                    update_file_info(file_trie, &ss_info, token);
                    token = strtok(NULL, ",");
                }
            } else {
                printf("Maximum storage servers reached.\n");
        }
        }
        char initial_message[BUFFER_SIZE] = "STORAGE_SERVER";
        printf("Sending initial message to storage server%d\n",strlen(initial_message));
        send(sock, initial_message, strlen(initial_message), 0);
        char heartbeat[BUFFER_SIZE];
        struct timeval timeout;
        timeout.tv_sec = 5;
        timeout.tv_usec = 0;

        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof timeout);

        while (1) {
            int bytes_received = recv(sock, heartbeat, sizeof(heartbeat) - 1, 0);
            if (bytes_received <= 0) {
                printf("Heartbeat not received. Breaking the loop.\n");
                break;
            }
            heartbeat[bytes_received] = '\0';
            printf("Heartbeat received: %s\n", heartbeat);
        }
        ss_info.is_active=0;
        for (int i = 0; i < write_client_count; i++) {
            if (write_clients[i].active && strcmp(write_clients[i].ss_ip, ss_info.ip) == 0 && write_clients[i].ss_port == ss_info.port_client) {
                write_clients[i].status = 2;
            }
        }
        printf("storage server disconnected\n");
        close(sock);
        
    }
    else
    {
        if (strncmp(buffer100, "write", 5) == 0) {
            char write_command[BUFFER_SIZE];
            char arg1[BUFFER_SIZE];
            sscanf(buffer100, "%s %s", write_command, arg1);

            for (int i = 0; i < write_client_count; i++) {
                if (strcmp(write_clients[i].file_path, arg1) == 0) {
                    write_clients[i].status = 1;
                    break;
                }
            }
            
        }
        close(sock);
    }
}

// Function to initialize the Naming Server
int start_naming_server(int port) {
    int server_fd;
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
    address.sin_port = htons(port);

    // Bind the socket to the address
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }

    // Start listening for incoming connections
    if (listen(server_fd, MAX_CONNECTIONS) < 0) {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    printf("Naming Server initialized on port %d\n", port);
    return server_fd;
}

// Function to accept storage server connections
void start_accepting_storage_servers(int storage_server_socket_fd) {
    struct sockaddr_in address;
    int addrlen = sizeof(address);
    pthread_t thread_id;

    printf("Naming Server is now accepting storage servers...\n");

    while (1) {
        int new_socket = accept(storage_server_socket_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
        if (new_socket < 0) {
            perror("accept");
            continue;
        }

        int *new_sock = malloc(sizeof(int));
        *new_sock = new_socket;

        if (pthread_create(&thread_id, NULL, handle_storage_server, (void *)new_sock) < 0) {
            perror("Could not create thread");
            free(new_sock);
        }

        pthread_detach(thread_id);
    }
}

// Thread function to handle individual client connections
void *handle_client(void *arg) {
    ClientConnection *client_conn = (ClientConnection *)arg;
    char buffer[BUFFER_SIZE];
    int bytes_read;

    // Acknowledge connection
    printf("Client connected from IP: %s, Port: %d\n",
           inet_ntoa(client_conn->client_addr.sin_addr),
           ntohs(client_conn->client_addr.sin_port));

    // Interact with client
    while ((bytes_read = read(client_conn->socket_fd, buffer, sizeof(buffer))) > 0) {
        buffer[bytes_read] = '\0'; // Null-terminate the buffer
        printf("Received message from client: %s\n", buffer);
        process_client_command(client_conn, buffer);
    }

    // Close the connection when done
    close(client_conn->socket_fd);
    free(client_conn);
    printf("Client disconnected.\n");

    return NULL;
}

// Function to initialize and start accepting client connections
void start_accepting_clients(int client_socket_fd) {
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    pthread_t client_thread;

    printf("Naming Server is now accepting clients...\n");

    // Infinite loop to accept multiple clients
    while (1) {
        ClientConnection *client_conn = (ClientConnection *)malloc(sizeof(ClientConnection));
        if (!client_conn) {
            perror("Failed to allocate memory for client connection");
            exit(EXIT_FAILURE);
        }

        // Accept a new client connection
        client_conn->socket_fd = accept(client_socket_fd, (struct sockaddr *)&client_addr, &client_len);
        if (client_conn->socket_fd < 0) {
            perror("Failed to accept client connection");
            free(client_conn);
            continue;
        }

        // Store the client address
        client_conn->client_addr = client_addr;

        // Create a new thread to handle the client
        if (pthread_create(&client_thread, NULL, handle_client, (void *)client_conn) != 0) {
            perror("Failed to create thread for client");
            free(client_conn);
            continue;
        }

        // Detach the thread so it can clean up after itself
        pthread_detach(client_thread);
    }
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <client_port> <storage_server_port>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    int client_port = atoi(argv[1]);
    int storage_server_port = atoi(argv[2]);

    // Initialize the Naming Server sockets
    int client_socket_fd = start_naming_server(client_port);
    int storage_server_socket_fd = start_naming_server(storage_server_port);

    // Initialize the trie for file information
    file_trie = create_trie();

    // Start accepting clients and storage servers
    pthread_t client_thread, storage_server_thread;

    if (pthread_create(&client_thread, NULL, (void *)start_accepting_clients, (void *)(intptr_t)client_socket_fd) != 0) {
        perror("Failed to create thread for accepting clients");
        exit(EXIT_FAILURE);
    }

    if (pthread_create(&storage_server_thread, NULL, (void *)start_accepting_storage_servers, (void *)(intptr_t)storage_server_socket_fd) != 0) {
        perror("Failed to create thread for accepting storage servers");
        exit(EXIT_FAILURE);
    }

    // Wait for threads to finish (they won't in this infinite loop scenario)
    pthread_join(client_thread, NULL);
    pthread_join(storage_server_thread, NULL);

    // Close server sockets after use
    close(client_socket_fd);
    close(storage_server_socket_fd);

    return 0;
}