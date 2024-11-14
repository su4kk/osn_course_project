
#define NAMING_SERVER_H
#define MAX_FILE_PATH_SIZE 256 
#include <arpa/inet.h>

#define MAX_CONNECTIONS 10
#define BUFFER_SIZE 256

#define MAX_CLIENTS 10   // Define a maximum number of clients
#define BUFFER_SIZE 256  // Define buffer size for data exchange
#define MAX_FILES 64     // Define a maximum number of files 


// Data structure for client connection
typedef struct {
    int socket_fd;
    struct sockaddr_in client_addr;
} ClientConnection;

typedef struct {
    char ip[INET_ADDRSTRLEN];
    int port_nm;
    int port_client;
    char accessible_paths[BUFFER_SIZE]; // Paths that are accessible
} StorageServerInfo;



typedef struct {
    char ip[INET_ADDRSTRLEN];
    int port_client;
    char file_path[MAX_FILE_PATH_SIZE]; // Simplified for example
} FILEINFO;

typedef struct {
    char ip[INET_ADDRSTRLEN];
    int nm_port;
    //char file_path[MAX_FILE_PATH_SIZE]; // Simplified for example
} NMHASH;

int start_naming_server(int port);
void start_accepting_clients(int server_socket_fd);

