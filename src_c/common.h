#ifndef STKT_COMMON_H
#define STKT_COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <stdarg.h>
#include <assert.h>

/* Zero-copy string slice */
typedef struct {
    const char* data;
    size_t len;
} StringView;

#define SV_FMT "%.*s"
#define SV_ARG(sv) ((int)(sv).len), ((sv).data)

static inline StringView sv_from_parts(const char* data, size_t len) {
    StringView sv;
    sv.data = data;
    sv.len = len;
    return sv;
}

static inline StringView sv_from_cstr(const char* cstr) {
    StringView sv;
    sv.data = cstr;
    sv.len = cstr ? strlen(cstr) : 0;
    return sv;
}

static inline bool sv_eq(StringView a, StringView b) {
    if (a.len != b.len) return false;
    return memcmp(a.data, b.data, a.len) == 0;
}

static inline bool sv_eq_cstr(StringView a, const char* cstr) {
    if (!cstr) return a.len == 0;
    size_t clen = strlen(cstr);
    if (a.len != clen) return false;
    return memcmp(a.data, cstr, clen) == 0;
}

/* Source code location */
typedef struct {
    const char* file;
    uint32_t line;
    uint32_t col;
} SourceLoc;

#endif /* STKT_COMMON_H */
