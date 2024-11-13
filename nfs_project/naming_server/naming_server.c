#include "naming_server.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <stdint.h>
#include "../common/utils.h"
#include <stdbool.h>

static StorageServerInfo storage_servers[MAX_CONNECTIONS];

static FILEINFO files[MAX_FILES];
static int server_count = 0;
static int filecount = 0;

FILEINFO *find_file_info(char* file_path) {
    for (int i = 0; i < filecount; i++) {
        if (strcmp(files[i].file_path, file_path) == 0) {
            return &files[i];
        }
    }
    return NULL; // File not found
}

void update_file_info(const StorageServerInfo *ss_info, const char *token) {
    files[filecount].port_client = ss_info->port_client;
    strncpy(files[filecount].ip, ss_info->ip, INET_ADDRSTRLEN);
    strncpy(files[filecount].file_path, token, MAX_FILE_PATH_SIZE);
    filecount++;
}

FILEINFO* find_directory_info(char *dir_path) {
    if (dir_path[strlen(dir_path) - 1] != '/') {
        strcat(dir_path, "/");
    }
    printf("Directory Path: %s\n", dir_path);
    size_t dir_len = strlen(dir_path);
    for (int i = 0; i < filecount; i++) {

        if (strncmp(files[i].file_path, dir_path, dir_len) == 0) {
            return &files[i];
        }
    }
    return NULL; // Directory not found
}

// Function to process commands from the client
void process_client_command(ClientConnection *client_conn, const char *command) {
    char cmd[BUFFER_SIZE], arg1[BUFFER_SIZE], arg2[BUFFER_SIZE];
    sscanf(command, "%s %s %s", cmd, arg1, arg2);
    printf("IN THE FUNCTION !! Command: %s\n", cmd);
    FILEINFO empty_file_info;

    printf(":%s:\n",cmd);
    printf("strcmp is %d\n",strncmp(cmd, "WRITE",5));


    if (strcmp(cmd, "READ") == 0) {
        // Handle READ command
        printf("Processing READ command for file: %s\n", arg1);
        FILEINFO *file_info = find_file_info(arg1);
        if (file_info == NULL) {
            const char *response = "File not found\n";
            //send(client_conn->socket_fd, response, strlen(response), 0);
            
            memset(&empty_file_info, 0, sizeof(FILEINFO));
            send(client_conn->socket_fd, &empty_file_info, sizeof(FILEINFO), 0);
            return;
        }
        
        char response[BUFFER_SIZE];
        /* snprintf(response, sizeof(response), "File found at IP: %s, Port: %d\n", file_info->ip, file_info->port_client);
        send(client_conn->socket_fd, response, strlen(response), 0); */
        printf("File found at IP: %s, Port: %d\n", file_info->ip, file_info->port_client);
        send(client_conn->socket_fd, file_info, sizeof(FILEINFO), 0);
        // Implement the logic to handle READ command
        
    } else if (strncmp(cmd, "write",5) == 0) {
        // Handle WRITE command
        printf("Processing WRITE command for file: %s\n", command);
        printf("Processing WRITE command for file: %s\n", arg1);
        FILEINFO *file_info = find_file_info(arg1);
        if (file_info == NULL) {
            const char *response = "File not found\n";
            send(client_conn->socket_fd, response, strlen(response), 0);
            return;
        }
        printf("File found at IP: %s, Port: %d\n", file_info->ip, file_info->port_client);
         send(client_conn->socket_fd, file_info, sizeof(FILEINFO), 0);
        // Implement the logic to handle WRITE command
    } else if (strcmp(cmd, "INFO") == 0) {
        // Handle INFO command
        printf("Processing INFO command for file: %s\n", arg1);
        FILEINFO *file_info = find_file_info(arg1);
        if (file_info == NULL) {
            memset(&empty_file_info, 0, sizeof(FILEINFO));
            send(client_conn->socket_fd, &empty_file_info, sizeof(FILEINFO), 0);
            return;
        }
        printf("File found at IP: %s, Port: %d\n", file_info->ip, file_info->port_client);
        send(client_conn->socket_fd, file_info, sizeof(FILEINFO), 0);
        // Implement the logic to handle INFO command
    } else if (strcmp(cmd, "STREAM") == 0) {
        // Handle STREAM command
        printf("Processing STREAM command for file: %s\n", arg1);
        FILEINFO *file_info = find_file_info(arg1);
        if (file_info == NULL) {
            //FILEINFO empty_file_info;
            memset(&empty_file_info, 0, sizeof(FILEINFO));
            printf("%doporordef\n",empty_file_info.port_client);
            empty_file_info.port_client = 0;
            strcpy(empty_file_info.file_path, "File not found");
            send(client_conn->socket_fd, &empty_file_info, sizeof(FILEINFO), 0);
            return;
        }

        printf("File found at IP: %s, Port: %d\n", file_info->ip, file_info->port_client);
        send(client_conn->socket_fd, file_info, sizeof(FILEINFO), 0);

    } else if (strcmp(cmd, "CREATE") == 0) {
        // Handle CREATE command
        printf("Processing CREATE command for file: %s\n", arg2);
        // char *tokens[3];
        // int i = 0;
        // char *token = strtok(arg1, " ");
        // while (token != NULL && i < 3) {
        //     tokens[i++] = token;
        //     token = strtok(NULL, " ");
        // }
        FILEINFO *dir_info = find_directory_info(arg1);
        if(dir_info == NULL){
            const char *response = "Directory not found\n";
            send(client_conn->socket_fd, response, strlen(response), 0);
            return;
        }
        printf("Directory found at IP: %s, Port: %d\n", dir_info->ip, dir_info->port_client);
        //send(client_conn->socket_fd, dir_info, sizeof(FILEINFO), 0);
        
        // Connect to the storage server with the obtained IP and Port
        int nm_port = -1;
        for (int i = 0; i < server_count; i++) {
            if ((strcmp(storage_servers[i].ip, dir_info->ip) == 0) &&  (storage_servers[i].port_client == dir_info->port_client)) {
                nm_port = storage_servers[i].port_nm;
                break;
            }
        }

        if (nm_port == -1) {
            perror("No matching storage server found");
            return;
        }

        //storage_addr.sin_port = htons(nm_port);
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
        if (inet_pton(AF_INET, dir_info->ip, &storage_addr.sin_addr) <= 0) {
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

        printf("Connected to storage server at IP: %s, Port: %d\n", dir_info->ip, nm_port);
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
        // Send the response back to the client
        if (strstr(storage_response, "success") != NULL) {
            // Add the file path to accessible paths of that storage server
            char full_path[MAX_FILE_PATH_SIZE];
            snprintf(full_path, sizeof(full_path), "%s/%s", arg1, arg2);
            for (int i = 0; i < server_count; i++) {
                if (strcmp(storage_servers[i].ip, dir_info->ip) == 0 && storage_servers[i].port_nm == nm_port) {
                    strcat(storage_servers[i].accessible_paths, ",");
                    strcat(storage_servers[i].accessible_paths, full_path);
                    break;
                }
            }

            // Add an entry to files
            strncpy(files[filecount].ip, dir_info->ip, INET_ADDRSTRLEN);
            strncpy(files[filecount].file_path, full_path, MAX_FILE_PATH_SIZE);
            files[filecount].port_client = dir_info->port_client;
            filecount++;
        }
        send(client_conn->socket_fd, storage_response, bytes_received, 0);
        close(storage_sock);
        
        // Implement the logic to handle CREATE command
    } else if (strcmp(cmd, "COPY") == 0) {
        // Handle COPY command
        printf("Processing COPY command from %s to %s\n", arg1, arg2);
        FILEINFO *file_info = find_file_info(arg1);
        if (file_info == NULL) {
            const char *response = "File not found\n";
            send(client_conn->socket_fd, response, strlen(response), 0);
            return;
        }
        printf("File found at IP: %s, Port: %d\n", file_info->ip, file_info->port_client);
        // Implement the logic to handle COPY command
    } 
    else if (strcmp(cmd, "DELETE") == 0) {
        // Handle DELETE command
        // Check if the path is a file or directory by extension
        bool is_file = strchr(arg1, '.') != NULL;

        if (is_file) {
            // Search for file
            FILEINFO *file_info = find_file_info(arg1);
            if (file_info == NULL) {
                const char *response = "File not found\n";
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

            // If deletion was successful, remove the file from the files array
            if (strstr(storage_response, "success") != NULL) {
                for (int i = 0; i < filecount; i++) {
                    if (strcmp(files[i].file_path, arg1) == 0) {
                        for (int j = i; j < filecount - 1; j++) {
                            files[j] = files[j + 1];
                        }
                        filecount--;
                        break;
                    }
                }
            }

            // Send the response back to the client
            send(client_conn->socket_fd, storage_response, bytes_received, 0);
            close(storage_sock);
        } else {
            // Search for directory
            FILEINFO *dir_info = find_directory_info(arg1);
            if (dir_info == NULL) {
                const char *response = "Directory not found\n";
                send(client_conn->socket_fd, response, strlen(response), 0);
                return;
            }
            printf("Directory found at IP: %s, Port: %d\n", dir_info->ip, dir_info->port_client);

            // Connect to the storage server with the obtained IP and Port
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
            // Create socket
            if ((storage_sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
                perror("Socket creation error");
                return;
            }

            storage_addr.sin_family = AF_INET;
            storage_addr.sin_port = htons(nm_port);

            // Convert IP address from text to binary form
            if (inet_pton(AF_INET, dir_info->ip, &storage_addr.sin_addr) <= 0) {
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

            printf("Connected to storage server at IP: %s, Port: %d\n", dir_info->ip, nm_port);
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

            // // If deletion was successful, remove the directory from the files array
            // if (strstr(storage_response, "success") != NULL) {
            //     for (int i = 0; i < filecount; i++) {
            //         if (strncmp(files[i].file_path, arg1, strlen(arg1)) == 0) {
            //             for (int j = i; j < filecount - 1; j++) {
            //                 files[j] = files[j + 1];
            //             }
            //             filecount--;
            //             i--; // Adjust index to check the next element
            //         }
            //     }
            // }

            // Send the response back to the client
            send(client_conn->socket_fd, storage_response, bytes_received, 0);
            close(storage_sock);
        }
        // printf("Processing DELETE command for file: %s\n", arg1);
        // FILEINFO *file_info = find_file_info(arg1);
        // if (file_info == NULL) {
        //     const char *response = "File not found\n";
        //     send(client_conn->socket_fd, response, strlen(response), 0);
        //     return;
        // }
        // printf("File found at IP: %s, Port: %d\n", file_info->ip, file_info->port_client);

        // // Connect to the storage server with the obtained IP and Port
        // int nm_port = -1;
        // for (int i = 0; i < server_count; i++) {
        //     if ((strcmp(storage_servers[i].ip, file_info->ip) == 0) && (storage_servers[i].port_client == file_info->port_client)) {
        //         nm_port = storage_servers[i].port_nm;
        //         break;
        //     }
        // }

        // if (nm_port == -1) {
        //     perror("No matching storage server found");
        //     return;
        // }

        // int storage_sock;
        // struct sockaddr_in storage_addr;
        // // Create socket
        // if ((storage_sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        //     perror("Socket creation error");
        //     return;
        // }

        // storage_addr.sin_family = AF_INET;
        // storage_addr.sin_port = htons(nm_port);

        // // Convert IP address from text to binary form
        // if (inet_pton(AF_INET, file_info->ip, &storage_addr.sin_addr) <= 0) {
        //     perror("Invalid address/ Address not supported");
        //     close(storage_sock);
        //     return;
        // }

        // // Connect to the storage server
        // if (connect(storage_sock, (struct sockaddr *)&storage_addr, sizeof(storage_addr)) < 0) {
        //     perror("Connection to storage server failed");
        //     close(storage_sock);
        //     return;
        // }

        // printf("Connected to storage server at IP: %s, Port: %d\n", file_info->ip, nm_port);
        // // Send the command to the storage server
        // send(storage_sock, command, strlen(command), 0);
        // // Receive the response from the storage server
        // char storage_response[BUFFER_SIZE];
        // int bytes_received = recv(storage_sock, storage_response, sizeof(storage_response), 0);
        // if (bytes_received < 0) {
        //     perror("Failed to receive response from storage server");
        //     close(storage_sock);
        //     return;
        // }
        // storage_response[bytes_received] = '\0'; // Null-terminate the response
        // printf("Response from storage server: %s\n", storage_response);

        // // If deletion was successful, remove the file from the files array
        // if (strstr(storage_response, "success") != NULL) {
        //     for (int i = 0; i < filecount; i++) {
        //         if (strcmp(files[i].file_path, arg1) == 0) {
        //             for (int j = i; j < filecount - 1; j++) {
        //                 files[j] = files[j + 1];
        //             }
        //             filecount--;
        //             break;
        //         }
        //     }
        // }

        // // Send the response back to the client
        // send(client_conn->socket_fd, storage_response, bytes_received, 0);
        // close(storage_sock);
    }
    else {
        printf("Unknown command: %s\n", cmd);
    }
}




// Function to handle each storage server connection in a new thread
void *handle_storage_server(void *socket_desc) {
    int sock = *(int *)socket_desc;
    free(socket_desc); // Free dynamically allocated memory

    StorageServerInfo ss_info;
    read(sock, &ss_info, sizeof(ss_info));

    // Store storage server info
    if (server_count < MAX_CONNECTIONS) {
        storage_servers[server_count++] = ss_info;
        printf("Storage Server Registered:\n");
        printf("IP: %s\n", ss_info.ip);
        printf("NM Port: %d\n", ss_info.port_nm);
        printf("Client Port: %d\n", ss_info.port_client);
        printf("Accessible Paths: %s\n", ss_info.accessible_paths);
        // Tokenize accessible paths using comma as delimiter
        char *token = strtok(ss_info.accessible_paths, ",");
        while (token != NULL) {
            //update_file_info(files, &filecount, &ss_info, token);
            update_file_info(&ss_info, token);
            token = strtok(NULL, ",");
        }
    } else {
        printf("Maximum storage servers reached.\n");
    }
    for(int i = 0; i < filecount; i++){  // debug
        printf("File Path: %s\n", files[i].file_path);
    }

    // Send initial message to identify as a storage server
    char initial_message[BUFFER_SIZE] = "STORAGE_SERVER";
    printf("Sending initial message to storage server%d\n",strlen(initial_message));
    send(sock, initial_message, strlen(initial_message), 0);
     while(1){}
    printf("storage server disconnected\n");
    close(sock);
    return NULL;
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