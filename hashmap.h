
#ifndef HASHMAP_H
#define HASHMAP_H

#define MAP_SIZE 1024

typedef struct Entry {
    char *key;
    char *value;
    struct Entry *next;
} Entry;

typedef struct HashMap {
    Entry *buckets[MAP_SIZE];
} HashMap;

HashMap* hashmap_create();

void hashmap_insert(HashMap *map, const char *key, const char *value);

char* hashmap_lookup(HashMap *map, const char *key);

void hashmap_delete(HashMap *map, const char *key);

void hashmap_destroy(HashMap *map);

int hashmap_save(HashMap *map, const char *filename);

HashMap* hashmap_load(const char *filename);

#endif
