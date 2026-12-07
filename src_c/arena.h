#ifndef STKT_ARENA_H
#define STKT_ARENA_H

#include "common.h"

typedef struct ArenaChunk {
    char* memory;
    size_t capacity;
    size_t offset;
    struct ArenaChunk* next;
} ArenaChunk;

typedef struct {
    ArenaChunk* current;
    size_t default_chunk_size;
} Arena;

/* Initialize an arena. default_chunk_size = 0 uses 64KB */
void arena_init(Arena* a, size_t default_chunk_size);

/* Allocate 8-byte aligned memory from the arena */
void* arena_alloc(Arena* a, size_t size);

/* Allocate zeroed memory from the arena */
void* arena_calloc(Arena* a, size_t size);

/* Duplicate a null-terminated string into the arena */
char* arena_strdup(Arena* a, const char* s);

/* Duplicate a StringView into a null-terminated string in the arena */
char* arena_strndup(Arena* a, const char* s, size_t len);

/* Reset all chunks for reuse without freeing system memory */
void arena_reset(Arena* a);

/* Release all chunks back to the system */
void arena_destroy(Arena* a);

#endif /* STKT_ARENA_H */
