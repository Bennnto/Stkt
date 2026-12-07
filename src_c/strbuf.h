#ifndef STKT_STRBUF_H
#define STKT_STRBUF_H

#include "common.h"

typedef struct {
    char* data;
    size_t len;
    size_t cap;
} StrBuf;

void strbuf_init(StrBuf* sb);
void strbuf_append(StrBuf* sb, const char* str);
void strbuf_append_len(StrBuf* sb, const char* str, size_t len);
void strbuf_append_char(StrBuf* sb, char c);
void strbuf_append_sv(StrBuf* sb, StringView sv);
void strbuf_printf(StrBuf* sb, const char* fmt, ...);
void strbuf_reset(StrBuf* sb);
void strbuf_free(StrBuf* sb);

#endif /* STKT_STRBUF_H */
