#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <arpa/inet.h>
#include "../common/utils.h"

#define MAX_CHILDREN 256

typedef struct TrieNode {
    struct TrieNode *children[MAX_CHILDREN];
    FILEINFO *file_info;
} TrieNode;

typedef struct {
    TrieNode *root;
} Trie;

TrieNode *create_trie_node() {
    printf("Creating trie node\n");
    TrieNode *node = (TrieNode *)malloc(sizeof(TrieNode));
    if (node) {
        for (int i = 0; i < MAX_CHILDREN; i++) {
            node->children[i] = NULL;
        }
        node->file_info = NULL;
    }
    return node;
}

Trie *create_trie() {
    printf("Creating trie\n");
    Trie *trie = (Trie *)malloc(sizeof(Trie));
    if (trie) {
        trie->root = create_trie_node();
    }
    return trie;
}

void update_file_info(Trie *trie, const StorageServerInfo *ss_info, const char *token) {
    printf("Updating file info via tries for %s\n", token);
    TrieNode *node = trie->root;
    for (int i = 0; token[i] != '\0'; i++) {
        int index = (unsigned char)token[i];
        if (!node->children[index]) {
            node->children[index] = create_trie_node();
        }
        node = node->children[index];
    }
    if (!node->file_info) {
        node->file_info = (FILEINFO *)malloc(sizeof(FILEINFO));
    }
    node->file_info->port_client = ss_info->port_client;
    strncpy(node->file_info->ip, ss_info->ip, INET_ADDRSTRLEN);
    strncpy(node->file_info->file_path, token, MAX_FILE_PATH_SIZE);
}

void update_file_info_fromdir(Trie *trie, const FILEINFO *ss_info, const char *token) {
    printf("Updating file info fromdir via tries for %s\n", token);
    TrieNode *node = trie->root;
    for (int i = 0; token[i] != '\0'; i++) {
        int index = (unsigned char)token[i];
        if (!node->children[index]) {
            node->children[index] = create_trie_node();
        }
        node = node->children[index];
    }
    if (!node->file_info) {
        node->file_info = (FILEINFO *)malloc(sizeof(FILEINFO));
    }
    node->file_info->port_client = ss_info->port_client;
    strncpy(node->file_info->ip, ss_info->ip, INET_ADDRSTRLEN);
    strncpy(node->file_info->file_path, token, MAX_FILE_PATH_SIZE);
}

FILEINFO *find_file_info(Trie *trie, const char *file_path) {
    printf("In function find_file_info\n");
    TrieNode *node = trie->root;
    for (int i = 0; file_path[i] != '\0'; i++) {
        int index = (unsigned char)file_path[i];
        if (!node->children[index]) {
            return NULL; // File not found
        }
        node = node->children[index];
    }
    return node->file_info;
}

FILEINFO* delete_file_info(Trie *trie, const char *file_path) {
    printf("In function delete_file_info\n");
    TrieNode *node = trie->root;
    for (int i = 0; file_path[i] != '\0'; i++) {
        int index = (unsigned char)file_path[i];
        if (!node->children[index]) {
            return NULL; // File not found
        }
        node = node->children[index];
    }
    FILEINFO *file_info = node->file_info;
    if (file_info) {
        free(file_info);
        node->file_info = NULL;
    }
    return file_info;
}

FILEINFO *find_directory_info(Trie *trie, const char *dir_path) {
    printf("In function find_directory_info\n");
    TrieNode *node = trie->root;
    for (int i = 0; dir_path[i] != '\0'; i++) {
        int index = (unsigned char)dir_path[i];
        if (!node->children[index]) {
            return NULL; // Directory not found
        }
        node = node->children[index];
    }
    return node->file_info;
}