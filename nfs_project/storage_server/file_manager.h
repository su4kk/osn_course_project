#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

void read_file(const char *file_path, int client_socket);
void write_file(const char *file_path, const char *data, int client_socket);
void get_file_info(const char *file_path, int client_socket);
void stream_audio_file(const char *file_path, int client_socket);
void create_file(const char *file_path, const char *file_name, int client_socket);
void copy_file(const char *source_path, const char *dest_path, int client_socket);

#endif // FILE_MANAGER_H