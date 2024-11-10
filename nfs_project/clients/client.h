#ifndef CLIENT_H
#define CLIENT_H

void read_file(const char *ns_ip, int ns_port, const char *file_path);
void write_file(const char *ns_ip, int ns_port, const char *file_path, const char *data);
void get_file_info(const char *ns_ip, int ns_port, const char *file_path);
void stream_audio_file(const char *ns_ip, int ns_port, const char *file_path);
void create_file(const char *ns_ip, int ns_port, const char *file_path, const char *file_name);
void copy_file(const char *ns_ip, int ns_port, const char *source_path, const char *dest_path);

#endif // CLIENT_Hs