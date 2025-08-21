
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hashmap.h"

static unsigned long hash_function(const char *str) {
    unsigned long hash = 5381;
    int c;
    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c;
    }
    return hash % MAP_SIZE;
}

HashMap* hashmap_create() {
    HashMap *map = (HashMap*)malloc(sizeof(HashMap));
    if (!map) return NULL;
    for (int i = 0; i < MAP_SIZE; i++) {
        map->buckets[i] = NULL;
    }
    return map;
}

void hashmap_insert(HashMap *map, const char *key, const char *value) {
    unsigned long index = hash_function(key);
    Entry *current = map->buckets[index];

    while (current != NULL) {
        if (strcmp(current->key, key) == 0) {
            free(current->value);
            current->value = strdup(value);
            return;
        }
        current = current->next;
    }

    Entry *new_entry = (Entry*)malloc(sizeof(Entry));
    if (!new_entry) return;
    new_entry->key = strdup(key);
    new_entry->value = strdup(value);
    new_entry->next = map->buckets[index];
    map->buckets[index] = new_entry;
}

char* hashmap_lookup(HashMap *map, const char *key) {
    unsigned long index = hash_function(key);
    Entry *current = map->buckets[index];
    while (current != NULL) {
        if (strcmp(current->key, key) == 0) {
            return current->value;
        }
        current = current->next;
    }
    return NULL;
}

void hashmap_delete(HashMap *map, const char *key) {
    unsigned long index = hash_function(key);
    Entry *current = map->buckets[index];
    Entry *prev = NULL;

    while (current != NULL) {
        if (strcmp(current->key, key) == 0) {
            if (prev == NULL) {
                map->buckets[index] = current->next;
            } else {
                prev->next = current->next;
            }
            free(current->key);
            free(current->value);
            free(current);
            return;
        }
        prev = current;
        current = current->next;
    }
}

void hashmap_destroy(HashMap *map) {
    for (int i = 0; i < MAP_SIZE; i++) {
        Entry *current = map->buckets[i];
        while (current != NULL) {
            Entry *temp = current;
            current = current->next;
            free(temp->key);
            free(temp->value);
            free(temp);
        }
    }
    free(map);
}

int hashmap_save(HashMap *map, const char *filename) {
    FILE *file = fopen(filename, "wb");
    if (!file) {
        perror("Failed to open file for writing");
        return -1;
    }

    for (int i = 0; i < MAP_SIZE; i++) {
        Entry *current = map->buckets[i];
        while (current != NULL) {
            size_t key_len = strlen(current->key);
            fwrite(&key_len, sizeof(size_t), 1, file);
            fwrite(current->key, sizeof(char), key_len, file);

            size_t val_len = strlen(current->value);
            fwrite(&val_len, sizeof(size_t), 1, file);
            fwrite(current->value, sizeof(char), val_len, file);

            current = current->next;
        }
    }

    fclose(file);
    return 0;
}

HashMap* hashmap_load(const char *filename) {
    FILE *file = fopen(filename, "rb");
    HashMap *map = hashmap_create();
    if (!map) return NULL;

    if (!file) {
        printf("No existing data file found. Starting with a new hashmap.\n");
        return map;
    }

    size_t len;
    char *key_buf = NULL;
    char *val_buf = NULL;

    while (fread(&len, sizeof(size_t), 1, file) == 1) {
        key_buf = (char*)malloc(len + 1);
        fread(key_buf, sizeof(char), len, file);
        key_buf[len] = '\0';

        fread(&len, sizeof(size_t), 1, file);
        val_buf = (char*)malloc(len + 1);
        fread(val_buf, sizeof(char), len, file);
        val_buf[len] = '\0';

        hashmap_insert(map, key_buf, val_buf);

        free(key_buf);
        free(val_buf);
    }

    fclose(file);
    printf("Successfully loaded hashmap data from %s\n", filename);
    return map;
}
