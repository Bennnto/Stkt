#include "arena.h"

#define DEFAULT_CHUNK_SIZE (64 * 1024)

static ArenaChunk* arena_new_chunk(size_t capacity) {
    ArenaChunk* chunk = (ArenaChunk*)malloc(sizeof(ArenaChunk));
    if (!chunk) {
        fprintf(stderr, "[FATAL] Out of memory creating arena chunk header\n");
        exit(1);
    }
    chunk->memory = (char*)malloc(capacity);
    if (!chunk->memory) {
        fprintf(stderr, "[FATAL] Out of memory creating arena chunk data (%zu bytes)\n", capacity);
        exit(1);
    }
    chunk->capacity = capacity;
    chunk->offset = 0;
    chunk->next = NULL;
    return chunk;
}

void arena_init(Arena* a, size_t default_chunk_size) {
    if (default_chunk_size == 0) {
        default_chunk_size = DEFAULT_CHUNK_SIZE;
    }
    a->default_chunk_size = default_chunk_size;
    a->current = arena_new_chunk(default_chunk_size);
}

void* arena_alloc(Arena* a, size_t size) {
    if (!a || size == 0) return NULL;

    /* 8-byte alignment */
    size = (size + 7) & ~((size_t)7);

    ArenaChunk* c = a->current;
    if (c->offset + size > c->capacity) {
        size_t new_cap = a->default_chunk_size;
        if (size > new_cap) {
            new_cap = size;
        }
        ArenaChunk* nc = arena_new_chunk(new_cap);
        nc->next = c;
        a->current = nc;
        c = nc;
    }

    void* ptr = (void*)(c->memory + c->offset);
    c->offset += size;
    return ptr;
}

void* arena_calloc(Arena* a, size_t size) {
    void* ptr = arena_alloc(a, size);
    if (ptr) {
        memset(ptr, 0, size);
    }
    return ptr;
}

char* arena_strdup(Arena* a, const char* s) {
    if (!s) return "";
    size_t len = strlen(s);
    return arena_strndup(a, s, len);
}

char* arena_strndup(Arena* a, const char* s, size_t len) {
    if (!s) return "";
    char* dest = (char*)arena_alloc(a, len + 1);
    memcpy(dest, s, len);
    dest[len] = '\0';
    return dest;
}

void arena_reset(Arena* a) {
    if (!a) return;
    ArenaChunk* c = a->current;
    while (c) {
        c->offset = 0;
        c = c->next;
    }
}

void arena_destroy(Arena* a) {
    if (!a) return;
    ArenaChunk* c = a->current;
    while (c) {
        ArenaChunk* next = c->next;
        free(c->memory);
        free(c);
        c = next;
    }
    a->current = NULL;
}
