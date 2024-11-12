#include "file_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>

#define BUFFER_SIZE 256

void read_file(const char *file_path, int client_socket) {
    int fd = open(file_path, O_RDONLY);
    if (fd < 0) {
        perror("Failed to open file");
        return;
    }

    char buffer[BUFFER_SIZE];
    ssize_t bytes_read;
    while ((bytes_read = read(fd, buffer, sizeof(buffer))) > 0) {
        send(client_socket, buffer, bytes_read, 0);
    }

    close(fd);
}

void write_file(const char *file_path, const char *data, int client_socket) {
    int fd = open(file_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        perror("Failed to open file");
        return;
    }

    ssize_t bytes_written = write(fd, data, strlen(data));
    if (bytes_written < 0) {
        perror("Failed to write to file");
    }

    close(fd);
}

void get_file_info(const char *file_path, int client_socket) {
    struct stat file_stat;
    if (stat(file_path, &file_stat) < 0) {
        perror("Failed to get file info");
        return;
    }

    char response[BUFFER_SIZE];
    snprintf(response, sizeof(response), "Size: %ld bytes, Permissions: %o", file_stat.st_size, file_stat.st_mode & 0777);
    send(client_socket, response, strlen(response), 0);
}

void stream_audio_file(const char *file_path, int client_socket) {
    read_file(file_path, client_socket);
}

void create_file(const char *file_path, const char *file_name, int client_socket) {
    char full_path[BUFFER_SIZE];
    snprintf(full_path, sizeof(full_path), "%s/%s", file_path, file_name);

    int fd = open(full_path, O_WRONLY | O_CREAT | O_EXCL, 0644);
    if (fd < 0) {
        perror("Failed to create file");
        return;
    }

    close(fd);
}

void copy_file(const char *source_path, const char *dest_path, int client_socket) {
    int src_fd = open(source_path, O_RDONLY);
    if (src_fd < 0) {
        perror("Failed to open source file");
        return;
    }

    int dest_fd = open(dest_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (dest_fd < 0) {
        perror("Failed to open destination file");
        close(src_fd);
        return;
    }

    char buffer[BUFFER_SIZE];
    ssize_t bytes_read;
    while ((bytes_read = read(src_fd, buffer, sizeof(buffer))) > 0) {
        write(dest_fd, buffer, bytes_read);
    }

    close(src_fd);
    close(dest_fd);
}


void stream_audio_file_binary(const char *file_path, int client_socket) {
    int fd = open(file_path, O_RDONLY);
    if (fd < 0) {
        perror("Failed to open audio file");
        return;
    }

    char buffer[BUFFER_SIZE];
    ssize_t bytes_read;
    while ((bytes_read = read(fd, buffer, sizeof(buffer))) > 0) {
        send(client_socket, buffer, bytes_read, 0);
    }

    close(fd);
}