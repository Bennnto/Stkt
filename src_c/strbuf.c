#include "strbuf.h"

#define STRBUF_DEFAULT_CAP 64

void strbuf_init(StrBuf* sb) {
    if (!sb) return;
    sb->data = (char*)malloc(STRBUF_DEFAULT_CAP);
    if (!sb->data) {
        fprintf(stderr, "[FATAL] Out of memory initializing StrBuf\n");
        exit(1);
    }
    sb->data[0] = '\0';
    sb->len = 0;
    sb->cap = STRBUF_DEFAULT_CAP;
}

void strbuf_append_len(StrBuf* sb, const char* str, size_t len) {
    if (!sb || !str || len == 0) return;

    /* Ensure initial allocation if initialized as zero struct */
    if (!sb->data || sb->cap == 0) {
        sb->cap = (len + 1 > STRBUF_DEFAULT_CAP) ? (len + 1) * 2 : STRBUF_DEFAULT_CAP;
        sb->data = (char*)malloc(sb->cap);
        if (!sb->data) {
            fprintf(stderr, "[FATAL] Out of memory expanding StrBuf\n");
            exit(1);
        }
        sb->len = 0;
        sb->data[0] = '\0';
    }

    /* Grow geometrically if capacity exceeded */
    if (sb->len + len + 1 > sb->cap) {
        size_t new_cap = sb->cap * 2;
        while (new_cap < sb->len + len + 1) {
            new_cap *= 2;
        }
        char* new_data = (char*)realloc(sb->data, new_cap);
        if (!new_data) {
            fprintf(stderr, "[FATAL] Out of memory expanding StrBuf\n");
            exit(1);
        }
        sb->data = new_data;
        sb->cap = new_cap;
    }

    memcpy(sb->data + sb->len, str, len);
    sb->len += len;
    sb->data[sb->len] = '\0';
}

void strbuf_append(StrBuf* sb, const char* str) {
    if (str) {
        strbuf_append_len(sb, str, strlen(str));
    }
}

void strbuf_append_char(StrBuf* sb, char c) {
    char buf[1] = { c };
    strbuf_append_len(sb, buf, 1);
}

void strbuf_append_sv(StrBuf* sb, StringView sv) {
    if (sv.data && sv.len > 0) {
        strbuf_append_len(sb, sv.data, sv.len);
    }
}

void strbuf_printf(StrBuf* sb, const char* fmt, ...) {
    if (!sb || !fmt) return;

    va_list args;
    va_start(args, fmt);
    va_list args_copy;
    va_copy(args_copy, args);

    int needed = vsnprintf(NULL, 0, fmt, args);
    va_end(args);

    if (needed < 0) {
        va_end(args_copy);
        return;
    }

    /* Ensure capacity for existing len + formatted text + null terminator */
    if (sb->len + (size_t)needed + 1 > sb->cap) {
        size_t new_cap = (sb->cap == 0) ? STRBUF_DEFAULT_CAP : sb->cap * 2;
        while (new_cap < sb->len + (size_t)needed + 1) {
            new_cap *= 2;
        }
        char* new_data = (char*)realloc(sb->data, new_cap);
        if (!new_data) {
            va_end(args_copy);
            fprintf(stderr, "[FATAL] Out of memory expanding StrBuf in printf\n");
            exit(1);
        }
        sb->data = new_data;
        sb->cap = new_cap;
    }

    vsnprintf(sb->data + sb->len, (size_t)needed + 1, fmt, args_copy);
    va_end(args_copy);
    sb->len += (size_t)needed;
}

void strbuf_reset(StrBuf* sb) {
    if (!sb) return;
    sb->len = 0;
    if (sb->data && sb->cap > 0) {
        sb->data[0] = '\0';
    }
}

void strbuf_free(StrBuf* sb) {
    if (!sb) return;
    if (sb->data) {
        free(sb->data);
        sb->data = NULL;
    }
    sb->len = 0;
    sb->cap = 0;
}
