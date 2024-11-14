#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#define CHUNK_SIZE 256
int main() {
    FILE *file;
    char buffer[256];

    // Open the file for reading
    file = fopen("temp/temp.txt", "r");
    if (file == NULL) {
        perror("Error opening file");
        return EXIT_FAILURE;
    }

    // Read the file line by line
    while (fgets(buffer, sizeof(buffer), file) != NULL) {
        printf("%s", buffer);
    }

    // Close the file

    fclose(file);
    
    for (ssize_t i = 0; i < strlen(buffer); i += CHUNK_SIZE) {
        // Open the file for appending
        FILE *file = fopen(, "a");
        printf("%s\n", file_path);
        if (file == NULL) {
            perror("Failed to open file");
            return;
        }

        ssize_t chunk_size = (bytes_received - i) < CHUNK_SIZE ? (bytes_received - i) : CHUNK_SIZE;
        printf("Writing chunk of size %ld\n", chunk_size);
        size_t bytes_written = fwrite(buffer + i, 1, chunk_size, file);
        if (bytes_written < chunk_size) {
            perror("Failed to write to file");
            fclose(file);
            return;
        }

        // Close the file after writing each chunk
        fclose(file);

        // Wait 0.5 seconds after writing each chunk
        usleep(500000); // 0.5 seconds
    }
    return EXIT_SUCCESS;
}