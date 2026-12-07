#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <stdarg.h>
#include <ctype.h>
#include <sys/time.h>
#include <unistd.h>
static int __attribute__((unused)) __stkt_argc = 0;
static char** __attribute__((unused)) __stkt_argv = NULL;
static inline __attribute__((unused)) void stkt_exit(int32_t code) { exit(code); }
static inline __attribute__((unused)) int32_t stkt_scan_i32() { int32_t v=0; if (scanf("%d", &v) != 1) return 0; return v; }
static inline __attribute__((unused)) double stkt_scan_f64() { double v=0; if (scanf("%lf", &v) != 1) return 0; return v; }
static inline __attribute__((unused)) char* stkt_scan_str() { char* b = (char*)malloc(1024); if (!b) return ""; if (!fgets(b, 1024, stdin)) { b[0] = 0; return b; } size_t l = strlen(b); if (l > 0 && b[l-1] == '\n') b[l-1] = 0; if (l > 1 && b[l-2] == '\r') b[l-2] = 0; return b; }
static inline __attribute__((unused)) bool stkt_scan_bool() { char b[16]; if (scanf("%15s", b) != 1) return false; return (strcmp(b, "true") == 0 || strcmp(b, "1") == 0); }
static inline __attribute__((unused)) char stkt_scan_char() { char c = 0; if (scanf(" %c", &c) != 1) return 0; return c; }
typedef struct __stkt_arena_chunk { char* memory; size_t capacity; size_t offset; struct __stkt_arena_chunk* next; } __stkt_arena_chunk;
typedef struct { __stkt_arena_chunk* current; size_t default_chunk_size; } __stkt_arena;
static inline __attribute__((unused)) int64_t stkt_arena_create(int32_t chunk_size) { if (chunk_size <= 0) chunk_size = 65536; __stkt_arena* a = (__stkt_arena*)malloc(sizeof(__stkt_arena)); a->default_chunk_size = (size_t)chunk_size; __stkt_arena_chunk* c = (__stkt_arena_chunk*)malloc(sizeof(__stkt_arena_chunk)); c->memory = (char*)malloc((size_t)chunk_size); c->capacity = (size_t)chunk_size; c->offset = 0; c->next = NULL; a->current = c; return (int64_t)(uintptr_t)a; }
static inline __attribute__((unused)) void* stkt_arena_alloc(__stkt_arena* a, size_t size) { if (!a) return NULL; size = (size + 7) & ~7; __stkt_arena_chunk* c = a->current; if (c->offset + size > c->capacity) { size_t new_cap = a->default_chunk_size; if (size > new_cap) new_cap = size; __stkt_arena_chunk* nc = (__stkt_arena_chunk*)malloc(sizeof(__stkt_arena_chunk)); nc->memory = (char*)malloc(new_cap); nc->capacity = new_cap; nc->offset = 0; nc->next = c; a->current = nc; c = nc; } void* ptr = (void*)(c->memory + c->offset); c->offset += size; return ptr; }
static inline __attribute__((unused)) char* stkt_arena_alloc_str(int64_t handle, const char* s) { __stkt_arena* a = (__stkt_arena*)(uintptr_t)handle; if (!a || !s) return ""; size_t len = strlen(s); char* dest = (char*)stkt_arena_alloc(a, len + 1); if (!dest) return ""; memcpy(dest, s, len); dest[len] = 0; return dest; }
static inline __attribute__((unused)) void stkt_arena_reset(int64_t handle) { __stkt_arena* a = (__stkt_arena*)(uintptr_t)handle; if (!a) return; __stkt_arena_chunk* c = a->current; while (c) { c->offset = 0; c = c->next; } }
static inline __attribute__((unused)) void stkt_arena_destroy(int64_t handle) { __stkt_arena* a = (__stkt_arena*)(uintptr_t)handle; if (!a) return; __stkt_arena_chunk* c = a->current; while (c) { __stkt_arena_chunk* next = c->next; if (c->memory) free(c->memory); free(c); c = next; } free(a); }
static inline __attribute__((unused)) char* stkt_format(const char* fmt, ...) { va_list args, args2; va_start(args, fmt); va_copy(args2, args); int len = vsnprintf(NULL, 0, fmt, args); va_end(args); if (len < 0) { va_end(args2); return ""; } char* b = (char*)malloc((size_t)len + 1); if (!b) { va_end(args2); return ""; } vsnprintf(b, (size_t)len + 1, fmt, args2); va_end(args2); return b; }
static inline __attribute__((unused)) char* __stkt_s_str(const char* s) { return (char*)(s ? s : ""); }
static inline __attribute__((unused)) char* __stkt_s_int(long long v) { return stkt_format("%lld", v); }
static inline __attribute__((unused)) char* __stkt_s_uint(unsigned long long v) { return stkt_format("%llu", v); }
static inline __attribute__((unused)) char* __stkt_s_dbl(double v) { return stkt_format("%f", v); }
static inline __attribute__((unused)) char* __stkt_s_char(char v) { return stkt_format("%c", v); }
static inline __attribute__((unused)) char* __stkt_s_bool(bool v) { return (char*)(v ? "true" : "false"); }
#define STKT_STR(x) _Generic((x), char*: __stkt_s_str, const char*: __stkt_s_str, bool: __stkt_s_bool, char: __stkt_s_char, float: __stkt_s_dbl, double: __stkt_s_dbl, unsigned char: __stkt_s_uint, unsigned short: __stkt_s_uint, unsigned int: __stkt_s_uint, unsigned long: __stkt_s_uint, unsigned long long: __stkt_s_uint, default: __stkt_s_int)(x)
static __attribute__((unused, noreturn)) void __stkt_stop(const char* file, int line, const char* msg) { fflush(stdout); fprintf(stderr, "%s:%d: runtime error: %s\n", file, line, msg); exit(1); }
static __attribute__((unused, noreturn)) void __stkt_stop_index(int64_t i, int64_t n, const char* file, int line) { char msg[96]; if (n == INT64_MAX) snprintf(msg, sizeof(msg), "index %lld is out of range", (long long)i); else snprintf(msg, sizeof(msg), "index %lld is out of range, the size is %lld", (long long)i, (long long)n); __stkt_stop(file, line, msg); }
static inline __attribute__((unused)) int64_t __stkt_at(int64_t i, int64_t n, const char* file, int line) { if (__builtin_expect(i < 0 || i >= n, 0)) __stkt_stop_index(i, n, file, line); return i; }
#define STKT_COUNT(x) (__builtin_types_compatible_p(__typeof__(x), __typeof__(&(x)[0])) ? INT64_MAX : (int64_t)((sizeof(x) + 0) / sizeof((x)[0])))
static inline __attribute__((unused)) int64_t __stkt_size(int64_t n, const char* file, int line) { if (n < 0) { char msg[64]; snprintf(msg, sizeof(msg), "an array cannot have size %lld", (long long)n); __stkt_stop(file, line, msg); } return n; }
#define STKT_DIV(a, op, b, line) ({ __auto_type __a = (a); __auto_type __b = (b); if (_Generic(__b, float: 0, double: 0, default: 1) && __b == 0) __stkt_stop(STKT_FILE, line, "division by zero"); __a op __b; })
static inline __attribute__((unused)) bool __stkt_same(const char* a, const char* b) { return strcmp(a ? a : "", b ? b : "") == 0; }
#define STKT_EQ(a, b) ({ __auto_type __a = (a); __auto_type __b = (b); _Generic(__a, char*: 1, const char*: 1, default: 0) ? __stkt_same((const char*)(uintptr_t)__a, (const char*)(uintptr_t)__b) : __a == __b; })
static bool __attribute__((unused)) __stkt_has_error = false;
static inline __attribute__((unused)) void __stkt_set_err() { __stkt_has_error = true; }
static inline __attribute__((unused)) void __stkt_clear_err() { __stkt_has_error = false; }

#define STKT_SLICE_DEFINE(TYPE, NAME) typedef struct { TYPE* data; size_t len; size_t cap; } __stkt_slice_buf_##NAME; typedef struct { __stkt_slice_buf_##NAME* buf; } NAME;
STKT_SLICE_DEFINE(int8_t, stkt_slice_i8)
STKT_SLICE_DEFINE(int16_t, stkt_slice_i16)
STKT_SLICE_DEFINE(int32_t, stkt_slice_i32)
STKT_SLICE_DEFINE(int64_t, stkt_slice_i64)
STKT_SLICE_DEFINE(uint8_t, stkt_slice_u8)
STKT_SLICE_DEFINE(uint16_t, stkt_slice_u16)
STKT_SLICE_DEFINE(uint32_t, stkt_slice_u32)
STKT_SLICE_DEFINE(uint64_t, stkt_slice_u64)
STKT_SLICE_DEFINE(float, stkt_slice_f32)
STKT_SLICE_DEFINE(double, stkt_slice_f64)
STKT_SLICE_DEFINE(bool, stkt_slice_bool)
STKT_SLICE_DEFINE(char, stkt_slice_char)
STKT_SLICE_DEFINE(char*, stkt_slice_str)
static inline __attribute__((unused)) int32_t __stkt_len_cstr(const void* s) { return s ? (int32_t)strlen((const char*)s) : 0; }
static inline __attribute__((unused)) int32_t __stkt_len_list(const void* buf) { return buf ? (int32_t)*(const size_t*)((const char*)buf + sizeof(void*)) : 0; }
#define STKT_LEN(x) ({ __auto_type __l = (x); void* __p; memcpy(&__p, &__l, sizeof(__p)); _Generic(__l, char*: __stkt_len_cstr, const char*: __stkt_len_cstr, default: __stkt_len_list)(__p); })
#define STKT_ITEM(x, i, line) (*({ __auto_type __l = (x); int64_t __i = (i); __stkt_at(__i, (int64_t)__l.buf->len, STKT_FILE, line); &__l.buf->data[__i]; }))
#define STKT_SLICE_INIT(s) do { (s).buf = malloc(sizeof(*((s).buf))); (s).buf->data = NULL; (s).buf->len = 0; (s).buf->cap = 0; } while(0)
#define STKT_NEW_LIST(type) ({ type __n; STKT_SLICE_INIT(__n); __n; })
#define STKT_SLICE_APPEND(s, val) do { __auto_type __val = (val); __auto_type __s = (s); if (__s.buf->len >= __s.buf->cap) { __s.buf->cap = (__s.buf->cap == 0) ? 4 : (__s.buf->cap * 2); __s.buf->data = realloc(__s.buf->data, __s.buf->cap * sizeof(*(__s.buf->data))); } __s.buf->data[__s.buf->len++] = __val; } while(0)
#define STKT_SLICE_POP(s, line) ({ __auto_type __s = (s); if (__s.buf->len == 0) __stkt_stop(STKT_FILE, line, "pop() on an empty list"); __s.buf->data[--(__s.buf->len)]; })
#define STKT_SLICE_LEN(s) ((int32_t)((s).buf->len))

static inline __attribute__((unused)) char* stkt_str_concat(const char* s1, const char* s2) { if (!s1) s1 = ""; if (!s2) s2 = ""; size_t l1 = strlen(s1); size_t l2 = strlen(s2); char* r = (char*)malloc(l1 + l2 + 1); if (!r) return ""; memcpy(r, s1, l1); memcpy(r + l1, s2, l2); r[l1 + l2] = 0; return r; }
#define __STKT_NUM(x) _Generic((x), char*: 0, const char*: 0, default: (x))
#define STKT_ADD(a, b) ({ __auto_type __a = (a); __auto_type __b = (b); _Generic(__a, char*: stkt_str_concat((const char*)(uintptr_t)__a, (const char*)(uintptr_t)__b), const char*: stkt_str_concat((const char*)(uintptr_t)__a, (const char*)(uintptr_t)__b), default: __STKT_NUM(__a) + __STKT_NUM(__b)); })
static inline __attribute__((unused)) char* stkt_str_slice(const char* s, int32_t start, int32_t end) { if (!s) return ""; int32_t l = (int32_t)strlen(s); if (start < 0) start = 0; if (end > l) end = l; if (start >= end) { char* e = (char*)malloc(1); e[0] = 0; return e; } int32_t sub_len = end - start; char* r = (char*)malloc(sub_len + 1); if (!r) return ""; memcpy(r, s + start, sub_len); r[sub_len] = 0; return r; }
static inline __attribute__((unused)) stkt_slice_str stkt_str_split(const char* s, const char* sep) { stkt_slice_str res; STKT_SLICE_INIT(res); if (!s || !sep) return res; size_t sl = strlen(sep); if (sl == 0) { STKT_SLICE_APPEND(res, strdup(s)); return res; } const char* curr = s; const char* found; while ((found = strstr(curr, sep)) != NULL) { size_t pl = found - curr; char* p = (char*)malloc(pl + 1); memcpy(p, curr, pl); p[pl] = 0; STKT_SLICE_APPEND(res, p); curr = found + sl; } STKT_SLICE_APPEND(res, strdup(curr)); return res; }
static inline __attribute__((unused)) char* stkt_str_trim(const char* s) { if (!s) return ""; while (isspace((unsigned char)*s)) s++; if (*s == 0) return strdup(""); const char* end = s + strlen(s) - 1; while (end > s && isspace((unsigned char)*end)) end--; size_t l = end - s + 1; char* r = (char*)malloc(l + 1); memcpy(r, s, l); r[l] = 0; return r; }
static inline __attribute__((unused)) bool stkt_str_contains(const char* s, const char* sub) { if (!s || !sub) return false; return strstr(s, sub) != NULL; }

typedef struct __stkt_map_entry_str_i32 { char* key; int32_t val; struct __stkt_map_entry_str_i32* next; } __stkt_map_entry_str_i32;
typedef struct { __stkt_map_entry_str_i32* buckets[64]; int32_t size; } __stkt_map_str_i32;
static inline __attribute__((unused)) uint32_t __stkt_hash_str(const char* s) { uint32_t h = 2166136261u; if (!s) return 0; while (*s) { h ^= (uint8_t)*s++; h *= 16777619u; } return h; }
static inline __attribute__((unused)) __stkt_map_str_i32* __stkt_map_create_str_i32() { return (__stkt_map_str_i32*)calloc(1, sizeof(__stkt_map_str_i32)); }
static inline __attribute__((unused)) void __stkt_map_set_str_i32(__stkt_map_str_i32* m, const char* key, int32_t val) { if (!m || !key) return; uint32_t idx = __stkt_hash_str(key) % 64; __stkt_map_entry_str_i32* curr = m->buckets[idx]; while (curr) { if (strcmp(curr->key, key) == 0) { curr->val = val; return; } curr = curr->next; } __stkt_map_entry_str_i32* entry = (__stkt_map_entry_str_i32*)malloc(sizeof(__stkt_map_entry_str_i32)); entry->key = strdup(key); entry->val = val; entry->next = m->buckets[idx]; m->buckets[idx] = entry; m->size++; }
static inline __attribute__((unused)) int32_t __stkt_map_get_str_i32(__stkt_map_str_i32* m, const char* key) { if (!m || !key) { __stkt_set_err(); return 0; } uint32_t idx = __stkt_hash_str(key) % 64; __stkt_map_entry_str_i32* curr = m->buckets[idx]; while (curr) { if (strcmp(curr->key, key) == 0) { return curr->val; } curr = curr->next; } __stkt_set_err(); return 0; }
static inline __attribute__((unused)) bool __stkt_map_has_str_i32(__stkt_map_str_i32* m, const char* key) { if (!m || !key) return false; uint32_t idx = __stkt_hash_str(key) % 64; __stkt_map_entry_str_i32* curr = m->buckets[idx]; while (curr) { if (strcmp(curr->key, key) == 0) return true; curr = curr->next; } return false; }
static inline __attribute__((unused)) stkt_slice_str __stkt_map_keys_str_i32(__stkt_map_str_i32* m) { stkt_slice_str res; STKT_SLICE_INIT(res); if (!m) return res; for (int i = 0; i < 64; i++) { __stkt_map_entry_str_i32* curr = m->buckets[i]; while (curr) { STKT_SLICE_APPEND(res, curr->key); curr = curr->next; } } return res; }
typedef struct __stkt_map_entry_str_str { char* key; char* val; struct __stkt_map_entry_str_str* next; } __stkt_map_entry_str_str;
typedef struct { __stkt_map_entry_str_str* buckets[64]; int32_t size; } __stkt_map_str_str;
static inline __attribute__((unused)) __stkt_map_str_str* __stkt_map_create_str_str() { return (__stkt_map_str_str*)calloc(1, sizeof(__stkt_map_str_str)); }
static inline __attribute__((unused)) void __stkt_map_set_str_str(__stkt_map_str_str* m, const char* key, const char* val) { if (!m || !key) return; uint32_t idx = __stkt_hash_str(key) % 64; __stkt_map_entry_str_str* curr = m->buckets[idx]; while (curr) { if (strcmp(curr->key, key) == 0) { if (curr->val) free(curr->val); curr->val = val ? strdup(val) : strdup(""); return; } curr = curr->next; } __stkt_map_entry_str_str* entry = (__stkt_map_entry_str_str*)malloc(sizeof(__stkt_map_entry_str_str)); entry->key = strdup(key); entry->val = val ? strdup(val) : strdup(""); entry->next = m->buckets[idx]; m->buckets[idx] = entry; m->size++; }
static inline __attribute__((unused)) char* __stkt_map_get_str_str(__stkt_map_str_str* m, const char* key) { if (!m || !key) { __stkt_set_err(); return ""; } uint32_t idx = __stkt_hash_str(key) % 64; __stkt_map_entry_str_str* curr = m->buckets[idx]; while (curr) { if (strcmp(curr->key, key) == 0) { return curr->val; } curr = curr->next; } __stkt_set_err(); return ""; }
static inline __attribute__((unused)) bool __stkt_map_has_str_str(__stkt_map_str_str* m, const char* key) { if (!m || !key) return false; uint32_t idx = __stkt_hash_str(key) % 64; __stkt_map_entry_str_str* curr = m->buckets[idx]; while (curr) { if (strcmp(curr->key, key) == 0) return true; curr = curr->next; } return false; }
static inline __attribute__((unused)) stkt_slice_str __stkt_map_keys_str_str(__stkt_map_str_str* m) { stkt_slice_str res; STKT_SLICE_INIT(res); if (!m) return res; for (int i = 0; i < 64; i++) { __stkt_map_entry_str_str* curr = m->buckets[i]; while (curr) { STKT_SLICE_APPEND(res, curr->key); curr = curr->next; } } return res; }

static inline __attribute__((unused)) bool stkt_file_exists(const char* path) { if (!path) return false; FILE* f = fopen(path, "r"); if (f) { fclose(f); return true; } return false; }
static inline __attribute__((unused)) bool stkt_file_write(const char* path, const char* content) { if (!path) return false; FILE* f = fopen(path, "w"); if (!f) return false; fputs(content ? content : "", f); fclose(f); return true; }
static inline __attribute__((unused)) bool stkt_file_append(const char* path, const char* content) { if (!path) return false; FILE* f = fopen(path, "a"); if (!f) return false; fputs(content ? content : "", f); fclose(f); return true; }
static inline __attribute__((unused)) int32_t stkt_file_size(const char* path) { if (!path) return -1; FILE* f = fopen(path, "rb"); if (!f) return -1; fseek(f, 0, SEEK_END); long s = ftell(f); fclose(f); return (int32_t)s; }
static inline __attribute__((unused)) char* stkt_file_read(const char* path) { if (!path) return ""; FILE* f = fopen(path, "rb"); if (!f) return ""; fseek(f, 0, SEEK_END); long s = ftell(f); fseek(f, 0, SEEK_SET); char* b = (char*)malloc(s + 1); if (!b) { fclose(f); return ""; } size_t r = fread(b, 1, s, f); b[r] = 0; fclose(f); return b; }

static inline __attribute__((unused)) int32_t stkt_args_count() { return (int32_t)__stkt_argc; }
static inline __attribute__((unused)) stkt_slice_str stkt_get_args() { stkt_slice_str args; STKT_SLICE_INIT(args); for (int i = 0; i < __stkt_argc; i++) { STKT_SLICE_APPEND(args, __stkt_argv[i]); } return args; }
static inline __attribute__((unused)) char* stkt_get_env(const char* key) { if (!key) return ""; char* v = getenv(key); return v ? v : (char*)""; }
static inline __attribute__((unused)) int32_t stkt_system(const char* cmd) { if (!cmd) return -1; return system(cmd); }
#if defined(__APPLE__)
extern int _NSGetExecutablePath(char* buf, uint32_t* size);
static inline __attribute__((unused)) char* __stkt_exe_path() { char buf[4096]; uint32_t size = sizeof(buf); return _NSGetExecutablePath(buf, &size) == 0 ? realpath(buf, NULL) : NULL; }
#else
static inline __attribute__((unused)) char* __stkt_exe_path() { return realpath("/proc/self/exe", NULL); }
#endif
static inline __attribute__((unused)) char* stkt_exe_dir() { char* path = __stkt_exe_path(); if (!path) return ""; char* slash = strrchr(path, '/'); if (slash) *slash = 0; return path; }

static inline __attribute__((unused)) int64_t stkt_time_now_ms() { struct timeval tv; gettimeofday(&tv, NULL); return ((int64_t)tv.tv_sec * 1000) + (tv.tv_usec / 1000); }
static inline __attribute__((unused)) int64_t stkt_time_now_us() { struct timeval tv; gettimeofday(&tv, NULL); return ((int64_t)tv.tv_sec * 1000000) + tv.tv_usec; }
static inline __attribute__((unused)) void stkt_time_sleep_ms(int32_t ms) { if (ms > 0) usleep((useconds_t)ms * 1000); }

typedef enum {
    TokenKind_TokEof,
    TokenKind_TokInt,
    TokenKind_TokStr,
    TokenKind_TokIdent,
    TokenKind_TokAssign,
    TokenKind_TokPlus,
    TokenKind_TokMinus,
    TokenKind_TokStar,
    TokenKind_TokSlash,
    TokenKind_TokLParen,
    TokenKind_TokRParen,
    TokenKind_TokLBrace,
    TokenKind_TokRBrace,
    TokenKind_TokLBracket,
    TokenKind_TokRBracket,
    TokenKind_TokLet,
    TokenKind_TokProc,
    TokenKind_TokIf,
    TokenKind_TokElse,
    TokenKind_TokWhile,
    TokenKind_TokReturn,
    TokenKind_TokOnscreen,
    TokenKind_TokOnkey,
    TokenKind_TokColon,
    TokenKind_TokComma,
    TokenKind_TokSemicolon,
    TokenKind_TokEq,
    TokenKind_TokNe,
    TokenKind_TokLt,
    TokenKind_TokGt,
    TokenKind_TokLe,
    TokenKind_TokGe,
    TokenKind_TokAnd,
    TokenKind_TokOr,
    TokenKind_TokNot,
    TokenKind_TokBreak,
    TokenKind_TokContinue,
    TokenKind_TokConst,
    TokenKind_TokFor,
    TokenKind_TokLoop,
    TokenKind_TokStep,
    TokenKind_TokIn,
    TokenKind_TokMatch,
    TokenKind_TokCase,
    TokenKind_TokDefault,
    TokenKind_TokQuestion,
    TokenKind_TokLambda,
    TokenKind_TokTrue,
    TokenKind_TokFalse,
    TokenKind_TokFloat,
    TokenKind_TokChar,
    TokenKind_TokType,
    TokenKind_TokDot,
    TokenKind_TokEnum,
    TokenKind_TokPop,
    TokenKind_TokAppend,
    TokenKind_TokLen,
    TokenKind_TokHMap,
    TokenKind_TokIsok,
    TokenKind_TokSync,
    TokenKind_TokExport,
    TokenKind_TokAs,
    TokenKind_TokPercent,
    TokenKind_TokAmp,
    TokenKind_TokPipe,
    TokenKind_TokCaret,
    TokenKind_TokTilde,
    TokenKind_TokShl,
    TokenKind_TokShr,
    TokenKind_TokUnknown,
} TokenKind;
STKT_SLICE_DEFINE(TokenKind, stkt_slice_TokenKind)
#undef __stkt_new_TokenKind
#define __stkt_new_TokenKind() ((TokenKind)0)
typedef struct Token Token;
STKT_SLICE_DEFINE(Token, stkt_slice_Token)
typedef struct LetNode LetNode;
STKT_SLICE_DEFINE(LetNode, stkt_slice_LetNode)
typedef struct AssignNode AssignNode;
STKT_SLICE_DEFINE(AssignNode, stkt_slice_AssignNode)
typedef struct WhileNode WhileNode;
STKT_SLICE_DEFINE(WhileNode, stkt_slice_WhileNode)
typedef struct IfNode IfNode;
STKT_SLICE_DEFINE(IfNode, stkt_slice_IfNode)
typedef struct PrintNode PrintNode;
STKT_SLICE_DEFINE(PrintNode, stkt_slice_PrintNode)
typedef struct ReturnNode ReturnNode;
STKT_SLICE_DEFINE(ReturnNode, stkt_slice_ReturnNode)
typedef struct ProcNode ProcNode;
STKT_SLICE_DEFINE(ProcNode, stkt_slice_ProcNode)
typedef struct ArrayDeclNode ArrayDeclNode;
STKT_SLICE_DEFINE(ArrayDeclNode, stkt_slice_ArrayDeclNode)
typedef struct CastNode CastNode;
STKT_SLICE_DEFINE(CastNode, stkt_slice_CastNode)
typedef struct BreakNode BreakNode;
STKT_SLICE_DEFINE(BreakNode, stkt_slice_BreakNode)
typedef struct ContinueNode ContinueNode;
STKT_SLICE_DEFINE(ContinueNode, stkt_slice_ContinueNode)
typedef struct ConstNode ConstNode;
STKT_SLICE_DEFINE(ConstNode, stkt_slice_ConstNode)
typedef struct ScanNode ScanNode;
STKT_SLICE_DEFINE(ScanNode, stkt_slice_ScanNode)
typedef struct InterpolatedStrNode InterpolatedStrNode;
STKT_SLICE_DEFINE(InterpolatedStrNode, stkt_slice_InterpolatedStrNode)
typedef struct ForNode ForNode;
STKT_SLICE_DEFINE(ForNode, stkt_slice_ForNode)
typedef struct LoopNode LoopNode;
STKT_SLICE_DEFINE(LoopNode, stkt_slice_LoopNode)
typedef struct ForinNode ForinNode;
STKT_SLICE_DEFINE(ForinNode, stkt_slice_ForinNode)
typedef struct CaseNode CaseNode;
STKT_SLICE_DEFINE(CaseNode, stkt_slice_CaseNode)
typedef struct MatchNode MatchNode;
STKT_SLICE_DEFINE(MatchNode, stkt_slice_MatchNode)
typedef struct TernaryNode TernaryNode;
STKT_SLICE_DEFINE(TernaryNode, stkt_slice_TernaryNode)
typedef struct UnaryNode UnaryNode;
STKT_SLICE_DEFINE(UnaryNode, stkt_slice_UnaryNode)
typedef struct LambdaNode LambdaNode;
STKT_SLICE_DEFINE(LambdaNode, stkt_slice_LambdaNode)
typedef struct TypeDeclNode TypeDeclNode;
STKT_SLICE_DEFINE(TypeDeclNode, stkt_slice_TypeDeclNode)
typedef struct FieldNode FieldNode;
STKT_SLICE_DEFINE(FieldNode, stkt_slice_FieldNode)
typedef struct EnumNode EnumNode;
STKT_SLICE_DEFINE(EnumNode, stkt_slice_EnumNode)
typedef struct EnumAccessNode EnumAccessNode;
STKT_SLICE_DEFINE(EnumAccessNode, stkt_slice_EnumAccessNode)
typedef struct StmtResult StmtResult;
STKT_SLICE_DEFINE(StmtResult, stkt_slice_StmtResult)
typedef struct SliceDeclNode SliceDeclNode;
STKT_SLICE_DEFINE(SliceDeclNode, stkt_slice_SliceDeclNode)
typedef struct AppendNode AppendNode;
STKT_SLICE_DEFINE(AppendNode, stkt_slice_AppendNode)
typedef struct PopNode PopNode;
STKT_SLICE_DEFINE(PopNode, stkt_slice_PopNode)
typedef struct IsOkNode IsOkNode;
STKT_SLICE_DEFINE(IsOkNode, stkt_slice_IsOkNode)
typedef struct SyncNode SyncNode;
STKT_SLICE_DEFINE(SyncNode, stkt_slice_SyncNode)
typedef struct OrNode OrNode;
STKT_SLICE_DEFINE(OrNode, stkt_slice_OrNode)
typedef struct RuntimeFeatures RuntimeFeatures;
STKT_SLICE_DEFINE(RuntimeFeatures, stkt_slice_RuntimeFeatures)
typedef struct ProgramParts ProgramParts;
STKT_SLICE_DEFINE(ProgramParts, stkt_slice_ProgramParts)
typedef struct GenCtx GenCtx;
STKT_SLICE_DEFINE(GenCtx, stkt_slice_GenCtx)
typedef struct ParseResult ParseResult;
STKT_SLICE_DEFINE(ParseResult, stkt_slice_ParseResult)
typedef struct CheckCtx CheckCtx;
STKT_SLICE_DEFINE(CheckCtx, stkt_slice_CheckCtx)
struct Token {
       TokenKind kind;
       int32_t val;
       float fval;
       char* text;
       int32_t next_pos;
       int32_t pos;
};
#undef __stkt_new_Token
#define __stkt_new_Token() ({ Token __v; __v.kind = __stkt_new_TokenKind(); __v.val = 0; __v.fval = 0; __v.text = ""; __v.next_pos = 0; __v.pos = 0; __v; })

struct LetNode {
       char* name;
       char* type_name;
       char* val;
       int32_t next;
};
#undef __stkt_new_LetNode
#define __stkt_new_LetNode() ({ LetNode __v; __v.name = ""; __v.type_name = ""; __v.val = ""; __v.next = 0; __v; })
struct AssignNode {
       char* name;
       char* val;
       int32_t next;
};
#undef __stkt_new_AssignNode
#define __stkt_new_AssignNode() ({ AssignNode __v; __v.name = ""; __v.val = ""; __v.next = 0; __v; })
struct WhileNode {
       char* cond;
       char* body;
       int32_t next;
};
#undef __stkt_new_WhileNode
#define __stkt_new_WhileNode() ({ WhileNode __v; __v.cond = ""; __v.body = ""; __v.next = 0; __v; })
struct IfNode {
       char* cond;
       char* body;
       char* else_body;
       int32_t next;
};
#undef __stkt_new_IfNode
#define __stkt_new_IfNode() ({ IfNode __v; __v.cond = ""; __v.body = ""; __v.else_body = ""; __v.next = 0; __v; })
struct PrintNode {
       char* val;
       char* type_name;
       int32_t next;
};
#undef __stkt_new_PrintNode
#define __stkt_new_PrintNode() ({ PrintNode __v; __v.val = ""; __v.type_name = ""; __v.next = 0; __v; })
struct ReturnNode {
       char* val;
       int32_t next;
};
#undef __stkt_new_ReturnNode
#define __stkt_new_ReturnNode() ({ ReturnNode __v; __v.val = ""; __v.next = 0; __v; })
struct ProcNode {
       char* name;
       char* ret_type;
       char* params;
       char* body;
       int32_t next;
};
#undef __stkt_new_ProcNode
#define __stkt_new_ProcNode() ({ ProcNode __v; __v.name = ""; __v.ret_type = ""; __v.params = ""; __v.body = ""; __v.next = 0; __v; })
struct ArrayDeclNode {
       char* name;
       char* size;
       char* type_name;
       char* element;
       int32_t next;
};
#undef __stkt_new_ArrayDeclNode
#define __stkt_new_ArrayDeclNode() ({ ArrayDeclNode __v; __v.name = ""; __v.size = ""; __v.type_name = ""; __v.element = ""; __v.next = 0; __v; })
struct CastNode {
       char* target_type;
       char* val;
       int32_t next;
};
#undef __stkt_new_CastNode
#define __stkt_new_CastNode() ({ CastNode __v; __v.target_type = ""; __v.val = ""; __v.next = 0; __v; })
struct BreakNode {
       int32_t next;
};
#undef __stkt_new_BreakNode
#define __stkt_new_BreakNode() ({ BreakNode __v; __v.next = 0; __v; })
struct ContinueNode {
       int32_t next;
};
#undef __stkt_new_ContinueNode
#define __stkt_new_ContinueNode() ({ ContinueNode __v; __v.next = 0; __v; })
struct ConstNode {
       char* name;
       char* type_name;
       char* val;
       int32_t next;
};
#undef __stkt_new_ConstNode
#define __stkt_new_ConstNode() ({ ConstNode __v; __v.name = ""; __v.type_name = ""; __v.val = ""; __v.next = 0; __v; })
struct ScanNode {
       char* type_name;
       int32_t next;
};
#undef __stkt_new_ScanNode
#define __stkt_new_ScanNode() ({ ScanNode __v; __v.type_name = ""; __v.next = 0; __v; })
struct InterpolatedStrNode {
       char* fmt_str;
       char* arg_str;
       int32_t next;
};
#undef __stkt_new_InterpolatedStrNode
#define __stkt_new_InterpolatedStrNode() ({ InterpolatedStrNode __v; __v.fmt_str = ""; __v.arg_str = ""; __v.next = 0; __v; })
struct ForNode {
       char* init;
       char* cond;
       char* iter;
       char* body;
       int32_t next;
};
#undef __stkt_new_ForNode
#define __stkt_new_ForNode() ({ ForNode __v; __v.init = ""; __v.cond = ""; __v.iter = ""; __v.body = ""; __v.next = 0; __v; })
struct LoopNode {
       char* times;
       char* step_val;
       char* body;
       int32_t next;
};
#undef __stkt_new_LoopNode
#define __stkt_new_LoopNode() ({ LoopNode __v; __v.times = ""; __v.step_val = ""; __v.body = ""; __v.next = 0; __v; })
struct ForinNode {
       char* ident;
       char* collection;
       char* body;
       int32_t next;
};
#undef __stkt_new_ForinNode
#define __stkt_new_ForinNode() ({ ForinNode __v; __v.ident = ""; __v.collection = ""; __v.body = ""; __v.next = 0; __v; })
struct CaseNode {
       char* target;
       char* body;
       bool is_default;
       int32_t next;
};
#undef __stkt_new_CaseNode
#define __stkt_new_CaseNode() ({ CaseNode __v; __v.target = ""; __v.body = ""; __v.is_default = 0; __v.next = 0; __v; })
struct MatchNode {
       char* cond;
       char* cases_code;
       int32_t next;
};
#undef __stkt_new_MatchNode
#define __stkt_new_MatchNode() ({ MatchNode __v; __v.cond = ""; __v.cases_code = ""; __v.next = 0; __v; })
struct TernaryNode {
       char* cond;
       char* true_block;
       char* false_block;
       int32_t next;
};
#undef __stkt_new_TernaryNode
#define __stkt_new_TernaryNode() ({ TernaryNode __v; __v.cond = ""; __v.true_block = ""; __v.false_block = ""; __v.next = 0; __v; })
struct UnaryNode {
       char* operand;
       char* ops;
       int32_t next;
};
#undef __stkt_new_UnaryNode
#define __stkt_new_UnaryNode() ({ UnaryNode __v; __v.operand = ""; __v.ops = ""; __v.next = 0; __v; })
struct LambdaNode {
       char* id;
       char* ret_type;
       char* params;
       char* body;
       int32_t next;
};
#undef __stkt_new_LambdaNode
#define __stkt_new_LambdaNode() ({ LambdaNode __v; __v.id = ""; __v.ret_type = ""; __v.params = ""; __v.body = ""; __v.next = 0; __v; })
struct TypeDeclNode {
       char* ident;
       char* fields;
       char* inits;
       int32_t next;
};
#undef __stkt_new_TypeDeclNode
#define __stkt_new_TypeDeclNode() ({ TypeDeclNode __v; __v.ident = ""; __v.fields = ""; __v.inits = ""; __v.next = 0; __v; })
struct FieldNode {
       char* ident;
       char* type_name;
       int32_t next;
};
#undef __stkt_new_FieldNode
#define __stkt_new_FieldNode() ({ FieldNode __v; __v.ident = ""; __v.type_name = ""; __v.next = 0; __v; })
struct EnumNode {
       char* ident;
       char* variants;
       int32_t next;
};
#undef __stkt_new_EnumNode
#define __stkt_new_EnumNode() ({ EnumNode __v; __v.ident = ""; __v.variants = ""; __v.next = 0; __v; })
struct EnumAccessNode {
       char* ident;
       char* variant;
       int32_t next;
};
#undef __stkt_new_EnumAccessNode
#define __stkt_new_EnumAccessNode() ({ EnumAccessNode __v; __v.ident = ""; __v.variant = ""; __v.next = 0; __v; })
struct StmtResult {
       char* code;
       int32_t next_pos;
};
#undef __stkt_new_StmtResult
#define __stkt_new_StmtResult() ({ StmtResult __v; __v.code = ""; __v.next_pos = 0; __v; })
struct SliceDeclNode {
       char* name;
       char* elem_type;
       char* elements;
       int32_t next;
};
#undef __stkt_new_SliceDeclNode
#define __stkt_new_SliceDeclNode() ({ SliceDeclNode __v; __v.name = ""; __v.elem_type = ""; __v.elements = ""; __v.next = 0; __v; })
struct AppendNode {
       char* arr;
       char* val;
       int32_t next;
};
#undef __stkt_new_AppendNode
#define __stkt_new_AppendNode() ({ AppendNode __v; __v.arr = ""; __v.val = ""; __v.next = 0; __v; })
struct PopNode {
       char* arr;
       int32_t next;
};
#undef __stkt_new_PopNode
#define __stkt_new_PopNode() ({ PopNode __v; __v.arr = ""; __v.next = 0; __v; })
struct IsOkNode {
       char* expr;
       char* msg;
       char* type_name;
       int32_t next;
};
#undef __stkt_new_IsOkNode
#define __stkt_new_IsOkNode() ({ IsOkNode __v; __v.expr = ""; __v.msg = ""; __v.type_name = ""; __v.next = 0; __v; })
struct SyncNode {
       char* module_path;
       char* alias;
       int32_t next;
};
#undef __stkt_new_SyncNode
#define __stkt_new_SyncNode() ({ SyncNode __v; __v.module_path = ""; __v.alias = ""; __v.next = 0; __v; })
struct OrNode {
       char* expr;
       char* fallback;
       char* type_name;
       int32_t next;
};
#undef __stkt_new_OrNode
#define __stkt_new_OrNode() ({ OrNode __v; __v.expr = ""; __v.fallback = ""; __v.type_name = ""; __v.next = 0; __v; })
struct RuntimeFeatures {
       bool needs_slices;
       bool needs_strings;
       bool needs_hmap;
       bool needs_io;
       bool needs_os;
       bool needs_error;
       bool needs_time;
};
#undef __stkt_new_RuntimeFeatures
#define __stkt_new_RuntimeFeatures() ({ RuntimeFeatures __v; __v.needs_slices = 0; __v.needs_strings = 0; __v.needs_hmap = 0; __v.needs_io = 0; __v.needs_os = 0; __v.needs_error = 0; __v.needs_time = 0; __v; })
struct ProgramParts {
       char* heads;
       char* types;
       char* decls;
       char* procs;
};
#undef __stkt_new_ProgramParts
#define __stkt_new_ProgramParts() ({ ProgramParts __v; __v.heads = ""; __v.types = ""; __v.decls = ""; __v.procs = ""; __v; })
struct GenCtx {
       char* src;
       char* path;
       int32_t start;
       stkt_slice_i32 marks;
};
#undef __stkt_new_GenCtx
#define __stkt_new_GenCtx() ({ GenCtx __v; __v.src = ""; __v.path = ""; __v.start = 0; __v.marks = STKT_NEW_LIST(stkt_slice_i32); __v; })







struct ParseResult {
       char* text;
       int32_t next_pos;
};
#undef __stkt_new_ParseResult
#define __stkt_new_ParseResult() ({ ParseResult __v; __v.text = ""; __v.next_pos = 0; __v; })

struct CheckCtx {
       char* src;
       char* path;
       stkt_slice_i32 nodes;
       stkt_slice_str texts;
       stkt_slice_str errs;
       stkt_slice_i32 state;
       stkt_slice_str def_names;
       stkt_slice_str def_types;
       stkt_slice_i32 def_info;
       stkt_slice_str mem_names;
       stkt_slice_str mem_types;
       stkt_slice_str var_names;
       stkt_slice_str var_types;
       stkt_slice_i32 var_info;
       stkt_slice_str mod_paths;
       stkt_slice_str mod_srcs;
       stkt_slice_str mod_aliases;
       stkt_slice_i32 mod_roots;
       stkt_slice_i32 mod_starts;
       stkt_slice_i32 marks;
};
#undef __stkt_new_CheckCtx
#define __stkt_new_CheckCtx() ({ CheckCtx __v; __v.src = ""; __v.path = ""; __v.nodes = STKT_NEW_LIST(stkt_slice_i32); __v.texts = STKT_NEW_LIST(stkt_slice_str); __v.errs = STKT_NEW_LIST(stkt_slice_str); __v.state = STKT_NEW_LIST(stkt_slice_i32); __v.def_names = STKT_NEW_LIST(stkt_slice_str); __v.def_types = STKT_NEW_LIST(stkt_slice_str); __v.def_info = STKT_NEW_LIST(stkt_slice_i32); __v.mem_names = STKT_NEW_LIST(stkt_slice_str); __v.mem_types = STKT_NEW_LIST(stkt_slice_str); __v.var_names = STKT_NEW_LIST(stkt_slice_str); __v.var_types = STKT_NEW_LIST(stkt_slice_str); __v.var_info = STKT_NEW_LIST(stkt_slice_i32); __v.mod_paths = STKT_NEW_LIST(stkt_slice_str); __v.mod_srcs = STKT_NEW_LIST(stkt_slice_str); __v.mod_aliases = STKT_NEW_LIST(stkt_slice_str); __v.mod_roots = STKT_NEW_LIST(stkt_slice_i32); __v.mod_starts = STKT_NEW_LIST(stkt_slice_i32); __v.marks = STKT_NEW_LIST(stkt_slice_i32); __v; })





int32_t mark_list();
int32_t mark_map_i32();
int32_t mark_map_str();
int32_t mark_module();
int32_t mark_c_math();
int32_t mark_struct();
int32_t mark_enum();
int32_t mark_text();

char* get_runtime_headers();
char* get_runtime_core();
char* get_runtime_slices();
char* get_runtime_error();
char* get_runtime_strings();
char* get_runtime_io();
char* get_runtime_hmap();
char* get_runtime_os();
char* get_runtime_time();
char* get_full_runtime();

int32_t diag_line(char* src, int32_t pos);
char* diag_format(char* path, char* src, int32_t pos, char* label, char* msg);

bool is_digit(char c);
bool is_alpha(char c);
bool is_primitive_type(char* word);
int32_t skip_whitespace(char* src, int32_t start);
TokenKind check_keyword(char* word);
Token next_token(char* src, int32_t start);
char* token_name(Token tok);
bool is_word(char* text);
bool starts_value(TokenKind kind);
bool is_valid_interp_var(char* var_expr);

char* to_c_type(char* stkt_t);
RuntimeFeatures detect_features(char* code);
bool is_c_number(char* c_type);
char* gen_default(char* c_type);
char* gen_let(LetNode node);
char* gen_assign(AssignNode node);
char* gen_if(IfNode node);
char* gen_while(WhileNode node);
char* gen_print(PrintNode node);
char* gen_return(ReturnNode node);
char* gen_proc(ProcNode node);
char* gen_break(BreakNode node);
char* gen_continue(ContinueNode node);
char* gen_const(ConstNode node);
char* gen_array_decl(ArrayDeclNode node);
char* gen_cast(CastNode node);
char* gen_interpolate(InterpolatedStrNode node);
char* gen_for(ForNode node);
char* gen_loop(LoopNode node);
char* gen_for_in(ForinNode node);
char* gen_ternary(TernaryNode node);
char* gen_unary(UnaryNode node);
char* gen_lambda(LambdaNode node);
char* gen_case(CaseNode node);
char* gen_match(MatchNode node);
char* gen_field(FieldNode node);
char* gen_enum(EnumNode node);
char* gen_enumaccess(EnumAccessNode node);
char* gen_type_head(char* ident);
char* gen_typedecl(TypeDeclNode node);
char* gen_scan(ScanNode node);
char* to_slice_c_type(char* elem_t);
char* gen_slice_decl(SliceDeclNode node);
char* gen_append(AppendNode node);
char* gen_isok(IsOkNode node);
char* gen_or(OrNode node);
char* gen_headers();
char* gen_runtime(RuntimeFeatures features);
char* gen_aliased_proc(ProcNode node, char* alias);
char* net_marker();
char* gen_program(char* procs, char* main_body, char* net_runtime);

bool file_exists(char* path);
bool write_text(char* path, char* content);
char* read_text(char* path);
bool append_text(char* path, char* content);
int32_t file_size(char* path);

int32_t arg_count();
stkt_slice_str get_args();
char* get_env(char* key);
char* exe_dir();
int32_t system_cmd(char* cmd);

bool is_already_sync(stkt_slice_str synced, char* file);
char* stdlib_path(char* file);
char* read_module(char* path);
char* clean_module_path(char* raw);
int32_t gen_mark(GenCtx g, int32_t pos);
int32_t mark_at(stkt_slice_i32 marks, int32_t i);
void stop_at(char* src, int32_t pos, char* msg);
int32_t expect_tok(char* src, int32_t start, TokenKind kind, char* what);
SyncNode parse_sync(char* src, int32_t start);
ParseResult parse_type(char* src, int32_t start);
ParseResult parse_params(char* src, int32_t start);
ParseResult parse_args(GenCtx g, int32_t start);
ParseResult parse_interpolated_str(GenCtx g, int32_t start, char* s_val, int32_t next_p);
ParseResult parse_lambda(char* src, int32_t start);
char* gen_method(int32_t mark, char* target, char* member, char* args);
ParseResult parse_postfix(GenCtx g, int32_t start, char* value);
ParseResult parse_scan(GenCtx g, int32_t start);
ParseResult parse_primary(GenCtx g, int32_t start);
ParseResult parse_term(GenCtx g, int32_t start);
bool is_number_text(char* text);
ParseResult parse_additive(GenCtx g, int32_t start);
ParseResult parse_shift(GenCtx g, int32_t start);
ParseResult parse_relational(GenCtx g, int32_t start);
ParseResult parse_equality(GenCtx g, int32_t start);
ParseResult parse_bit_and(GenCtx g, int32_t start);
ParseResult parse_bit_xor(GenCtx g, int32_t start);
ParseResult parse_bit_or(GenCtx g, int32_t start);
ParseResult parse_logical_and(GenCtx g, int32_t start);
ParseResult parse_expr(GenCtx g, int32_t start);
ParseResult parse_ternary(GenCtx g, int32_t start);
ParseResult parse_slice_elems(GenCtx g, int32_t start, char* name);
StmtResult parse_array_decl(GenCtx g, int32_t start);
StmtResult parse_let(GenCtx g, int32_t start);
StmtResult parse_const(GenCtx g, int32_t start);
StmtResult parse_append(GenCtx g, int32_t start);
StmtResult parse_expr_stmt(GenCtx g, int32_t start);
StmtResult parse_return(GenCtx g, int32_t start);
TypeDeclNode parse_typedecl(char* src, int32_t start);
EnumNode parse_enum(char* src, int32_t start);
StmtResult parse_block(GenCtx g, int32_t start);
StmtResult parse_if(GenCtx g, int32_t start);
ParseResult parse_for_part(GenCtx g, int32_t start);
StmtResult parse_for(GenCtx g, int32_t start);
StmtResult parse_loop(GenCtx g, int32_t start);
StmtResult parse_match(GenCtx g, int32_t start);
StmtResult parse_stmt(GenCtx g, int32_t start);
ProcNode parse_proc(GenCtx g, int32_t start);
char* extract_lambdas(GenCtx g);
char* gen_file_line(char* path);
ProgramParts parse_program_defs(GenCtx g, char* alias, stkt_slice_str synced_files, stkt_slice_str files, stkt_slice_i32 starts);
GenCtx gen_file(char* src, char* path, stkt_slice_str files, stkt_slice_i32 starts, stkt_slice_i32 marks);
char* parse_program(char* src, char* path, stkt_slice_str files, stkt_slice_i32 starts, stkt_slice_i32 marks);

int32_t tree_get(stkt_slice_i32 xs, int32_t i);
void tree_set(stkt_slice_i32 xs, int32_t i, int32_t v);
char* tree_str(stkt_slice_str xs, int32_t i);
void tree_push(stkt_slice_i32 xs, int32_t v);
void tree_push_str(stkt_slice_str xs, char* v);
int32_t tree_size(stkt_slice_i32 xs);
int32_t tree_count(stkt_slice_str xs);
void tree_cut(stkt_slice_i32 xs, int32_t n);
void tree_cut_str(stkt_slice_str xs, int32_t n);
int32_t state_pos();
int32_t state_failed();
int32_t state_loops();
int32_t state_floor();
int32_t state_block();
int32_t state_file();
int32_t state_stop();
int32_t state_depth();
int32_t tree_new(CheckCtx cx, char* kind, int32_t pos, char* text);
char* tree_kind(CheckCtx cx, int32_t id);
char* tree_text(CheckCtx cx, int32_t id);
int32_t tree_a(CheckCtx cx, int32_t id);
int32_t tree_b(CheckCtx cx, int32_t id);
int32_t tree_c(CheckCtx cx, int32_t id);
int32_t tree_next(CheckCtx cx, int32_t id);
int32_t tree_pos(CheckCtx cx, int32_t id);
void tree_set_next(CheckCtx cx, int32_t id, int32_t next);
void tree_set_text(CheckCtx cx, int32_t id, char* text);
void tree_set_str(stkt_slice_str xs, int32_t i, char* v);
int32_t tree_link(CheckCtx cx, int32_t id, int32_t a, int32_t b, int32_t c);
int32_t tree_start(CheckCtx cx, int32_t id);

Token build_peek(CheckCtx cx);
void build_goto(CheckCtx cx, int32_t pos);
void build_fail(CheckCtx cx, int32_t pos, char* msg);
void build_unexpected(CheckCtx cx, Token tok, char* what);
Token build_expect(CheckCtx cx, TokenKind kind, char* what);
bool build_accept(CheckCtx cx, TokenKind kind);
char* build_type_name(char* name);
char* build_type_text(CheckCtx cx);
int32_t build_type(CheckCtx cx);
int32_t build_params(CheckCtx cx);
int32_t build_values(CheckCtx cx, TokenKind close, char* what);
int32_t build_string(CheckCtx cx, Token tok);
int32_t build_postfix(CheckCtx cx, int32_t start);
int32_t build_scan(CheckCtx cx, int32_t pos);
int32_t build_primary(CheckCtx cx);
int32_t build_level(TokenKind kind);
int32_t build_binary(CheckCtx cx, int32_t level);
int32_t build_value(CheckCtx cx);
int32_t build_block(CheckCtx cx);
int32_t build_let(CheckCtx cx);
int32_t build_expr_stmt(CheckCtx cx);
int32_t build_if(CheckCtx cx);
int32_t build_for_part(CheckCtx cx);
int32_t build_for(CheckCtx cx);
int32_t build_match(CheckCtx cx);
int32_t build_struct(CheckCtx cx);
int32_t build_enum(CheckCtx cx);
int32_t build_stmt(CheckCtx cx);
int32_t build_fn(CheckCtx cx);
int32_t build_top(CheckCtx cx);
int32_t build_tree(CheckCtx cx);

void check_fail_at(CheckCtx cx, int32_t pos, char* msg);
void check_fail(CheckCtx cx, int32_t id, char* msg);
bool check_starts(char* text, char* start);
char* check_show(char* t);
char* check_plural(int32_t n, char* word);
void check_mark(CheckCtx cx, int32_t pos, int32_t mark);
int32_t check_int_bits(char* t);
bool check_is_float(char* t);
bool check_is_number(char* t);
bool check_is_list(char* t);
bool check_is_map(char* t);
bool check_is_str(char* t);
char* check_map_value(char* t);
int32_t check_def_private();
int32_t check_def_fn();
int32_t check_def_struct();
int32_t check_def_enum();
int32_t check_def_alias();
int32_t check_def_kind(CheckCtx cx, int32_t def);
int32_t check_def_first(CheckCtx cx, int32_t def);
int32_t check_def_count(CheckCtx cx, int32_t def);
int32_t check_def_file(CheckCtx cx, int32_t def);
int32_t check_find_def(CheckCtx cx, char* name, char* what);
bool check_is_enum(CheckCtx cx, char* t);
bool check_fits(CheckCtx cx, char* want, char* got);
char* check_number_pair(CheckCtx cx, char* left, char* right);
bool check_int_fits(char* digits, bool negative, char* t);
void check_match(CheckCtx cx, char* want, char* got, int32_t id, char* what);
void check_want(CheckCtx cx, char* want, int32_t id, char* what);
void check_elems(CheckCtx cx, char* want, int32_t first);
void check_cond(CheckCtx cx, int32_t id);
void check_whole(CheckCtx cx, int32_t id, char* what);
void check_printable(CheckCtx cx, int32_t id);
char* check_type(CheckCtx cx, int32_t id);
void check_name(CheckCtx cx, int32_t pos, char* name);
void check_declare(CheckCtx cx, int32_t pos, char* name, char* t, int32_t info);
int32_t check_find_var(CheckCtx cx, char* name);
void check_unknown(CheckCtx cx, int32_t id, char* name);
int32_t check_find_fn(CheckCtx cx, char* name);
char* check_fn_type(CheckCtx cx, int32_t def);
void check_args(CheckCtx cx, int32_t def, char* name, int32_t pos, int32_t self, char* self_type, int32_t args);
void check_rest(CheckCtx cx, int32_t args);
char* check_call_def(CheckCtx cx, int32_t def, char* name, int32_t pos, int32_t self, char* self_type, int32_t args);
char* check_call_value(CheckCtx cx, char* t, char* name, int32_t pos, int32_t args);
char* check_call(CheckCtx cx, int32_t id);
char* check_map_method(CheckCtx cx, int32_t id, char* map_type);
char* check_str_method(CheckCtx cx, int32_t id);
int32_t check_c_math(char* name);
char* check_method(CheckCtx cx, int32_t id);
int32_t check_find_member(CheckCtx cx, int32_t def, char* name);
char* check_member(CheckCtx cx, int32_t id);
char* check_index(CheckCtx cx, int32_t id);
bool check_is_zero(CheckCtx cx, int32_t id);
char* check_binary(CheckCtx cx, int32_t id);
char* check_unary(CheckCtx cx, int32_t id);
char* check_cast(CheckCtx cx, int32_t id);
char* check_ternary(CheckCtx cx, int32_t id);
bool check_has_break(CheckCtx cx, int32_t first);
bool check_is_complete(CheckCtx cx, int32_t id);
bool check_ends(CheckCtx cx, int32_t first);
void check_body(CheckCtx cx, int32_t params, char* ret_type, int32_t body);
char* check_ret_type(CheckCtx cx, int32_t id);
char* check_lambda(CheckCtx cx, int32_t id);
char* check_expr(CheckCtx cx, int32_t id);
void check_close(CheckCtx cx, int32_t start);
int32_t check_enter(CheckCtx cx);
void check_leave(CheckCtx cx, int32_t defs);
void check_block(CheckCtx cx, int32_t block);
void check_loop_body(CheckCtx cx, int32_t block);
int32_t check_text_size(char* text);
void check_let(CheckCtx cx, int32_t id);
bool check_int_fits_count(int32_t size, char* room);
void check_array(CheckCtx cx, int32_t id);
void check_assign(CheckCtx cx, int32_t id);
bool check_is_fixed_int(CheckCtx cx, int32_t id);
int32_t check_fixed_value(CheckCtx cx, int32_t id);
bool check_is_fixed(CheckCtx cx, int32_t id);
void check_match_stmt(CheckCtx cx, int32_t id);
void check_return(CheckCtx cx, int32_t id);
void check_forin(CheckCtx cx, int32_t id);
void check_for(CheckCtx cx, int32_t id);
void check_stmts(CheckCtx cx, int32_t first);
void check_stmt(CheckCtx cx, int32_t id);
void check_add_def(CheckCtx cx, int32_t pos, char* name, char* t, int32_t kind, int32_t first);
void check_add_member(CheckCtx cx, char* name, char* t);
void check_collect_type(CheckCtx cx, int32_t id);
void check_members(CheckCtx cx, int32_t id);
void check_collect_fn(CheckCtx cx, int32_t id, bool is_exported);
void check_builtin(CheckCtx cx, char* spec);
void check_builtins(CheckCtx cx);
CheckCtx check_in_file(CheckCtx cx, int32_t file);
void check_load(CheckCtx cx, char* path, char* alias);
bool check_export_later(CheckCtx cx, int32_t root, char* name);
void check_incl(CheckCtx cx, int32_t id);
int32_t check_program(char* path, stkt_slice_str mod_paths, stkt_slice_i32 mod_starts, stkt_slice_i32 marks);


#undef STKT_FILE
#define STKT_FILE "compiler/main.stkt"
#undef STKT_FILE
#define STKT_FILE "compiler/token.stkt"

#undef STKT_FILE
#define STKT_FILE "compiler/main.stkt"
#undef STKT_FILE
#define STKT_FILE "compiler/ast.stkt"
int32_t mark_list() {
        return 1;
}

int32_t mark_map_i32() {
        return 2;
}

int32_t mark_map_str() {
        return 3;
}

int32_t mark_module() {
        return 4;
}

int32_t mark_c_math() {
        return 5;
}

int32_t mark_struct() {
        return 6;
}

int32_t mark_enum() {
        return 7;
}

int32_t mark_text() {
        return 8;
}


#undef STKT_FILE
#define STKT_FILE "compiler/main.stkt"
#undef STKT_FILE
#define STKT_FILE "compiler/runtime.stkt"
char* get_runtime_headers() {
        char* out = "";
        out = STKT_ADD(out, "#define _GNU_SOURCE\n");
        out = STKT_ADD(out, "#include <stdio.h>\n");
        out = STKT_ADD(out, "#include <stdlib.h>\n");
        out = STKT_ADD(out, "#include <stdint.h>\n");
        out = STKT_ADD(out, "#include <stdbool.h>\n");
        out = STKT_ADD(out, "#include <string.h>\n");
        out = STKT_ADD(out, "#include <math.h>\n");
        out = STKT_ADD(out, "#include <stdarg.h>\n");
        out = STKT_ADD(out, "#include <ctype.h>\n");
        out = STKT_ADD(out, "#include <sys/time.h>\n");
        out = STKT_ADD(out, "#include <unistd.h>\n");
        return out;
}

char* get_runtime_core() {
        char* out = "";
        out = STKT_ADD(out, "static int __attribute__((unused)) __stkt_argc = 0;\n");
        out = STKT_ADD(out, "static char** __attribute__((unused)) __stkt_argv = NULL;\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) void stkt_exit(int32_t code) { exit(code); }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) int32_t stkt_scan_i32() { int32_t v=0; if (scanf(\"%d\", &v) != 1) return 0; return v; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) double stkt_scan_f64() { double v=0; if (scanf(\"%lf\", &v) != 1) return 0; return v; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) char* stkt_scan_str() { char* b = (char*)malloc(1024); if (!b) return \"\"; if (!fgets(b, 1024, stdin)) { b[0] = 0; return b; } size_t l = strlen(b); if (l > 0 && b[l-1] == '\\n') b[l-1] = 0; if (l > 1 && b[l-2] == '\\r') b[l-2] = 0; return b; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) bool stkt_scan_bool() { char b[16]; if (scanf(\"%15s\", b) != 1) return false; return (strcmp(b, \"true\") == 0 || strcmp(b, \"1\") == 0); }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) char stkt_scan_char() { char c = 0; if (scanf(\" %c\", &c) != 1) return 0; return c; }\n");
        out = STKT_ADD(out, "typedef struct __stkt_arena_chunk { char* memory; size_t capacity; size_t offset; struct __stkt_arena_chunk* next; } __stkt_arena_chunk;\n");
        out = STKT_ADD(out, "typedef struct { __stkt_arena_chunk* current; size_t default_chunk_size; } __stkt_arena;\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) int64_t stkt_arena_create(int32_t chunk_size) { if (chunk_size <= 0) chunk_size = 65536; __stkt_arena* a = (__stkt_arena*)malloc(sizeof(__stkt_arena)); a->default_chunk_size = (size_t)chunk_size; __stkt_arena_chunk* c = (__stkt_arena_chunk*)malloc(sizeof(__stkt_arena_chunk)); c->memory = (char*)malloc((size_t)chunk_size); c->capacity = (size_t)chunk_size; c->offset = 0; c->next = NULL; a->current = c; return (int64_t)(uintptr_t)a; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) void* stkt_arena_alloc(__stkt_arena* a, size_t size) { if (!a) return NULL; size = (size + 7) & ~7; __stkt_arena_chunk* c = a->current; if (c->offset + size > c->capacity) { size_t new_cap = a->default_chunk_size; if (size > new_cap) new_cap = size; __stkt_arena_chunk* nc = (__stkt_arena_chunk*)malloc(sizeof(__stkt_arena_chunk)); nc->memory = (char*)malloc(new_cap); nc->capacity = new_cap; nc->offset = 0; nc->next = c; a->current = nc; c = nc; } void* ptr = (void*)(c->memory + c->offset); c->offset += size; return ptr; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) char* stkt_arena_alloc_str(int64_t handle, const char* s) { __stkt_arena* a = (__stkt_arena*)(uintptr_t)handle; if (!a || !s) return \"\"; size_t len = strlen(s); char* dest = (char*)stkt_arena_alloc(a, len + 1); if (!dest) return \"\"; memcpy(dest, s, len); dest[len] = 0; return dest; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) void stkt_arena_reset(int64_t handle) { __stkt_arena* a = (__stkt_arena*)(uintptr_t)handle; if (!a) return; __stkt_arena_chunk* c = a->current; while (c) { c->offset = 0; c = c->next; } }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) void stkt_arena_destroy(int64_t handle) { __stkt_arena* a = (__stkt_arena*)(uintptr_t)handle; if (!a) return; __stkt_arena_chunk* c = a->current; while (c) { __stkt_arena_chunk* next = c->next; if (c->memory) free(c->memory); free(c); c = next; } free(a); }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) char* stkt_format(const char* fmt, ...) { va_list args, args2; va_start(args, fmt); va_copy(args2, args); int len = vsnprintf(NULL, 0, fmt, args); va_end(args); if (len < 0) { va_end(args2); return \"\"; } char* b = (char*)malloc((size_t)len + 1); if (!b) { va_end(args2); return \"\"; } vsnprintf(b, (size_t)len + 1, fmt, args2); va_end(args2); return b; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) char* __stkt_s_str(const char* s) { return (char*)(s ? s : \"\"); }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) char* __stkt_s_int(long long v) { return stkt_format(\"%lld\", v); }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) char* __stkt_s_uint(unsigned long long v) { return stkt_format(\"%llu\", v); }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) char* __stkt_s_dbl(double v) { return stkt_format(\"%f\", v); }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) char* __stkt_s_char(char v) { return stkt_format(\"%c\", v); }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) char* __stkt_s_bool(bool v) { return (char*)(v ? \"true\" : \"false\"); }\n");
        out = STKT_ADD(out, "#define STKT_STR(x) _Generic((x), char*: __stkt_s_str, const char*: __stkt_s_str, bool: __stkt_s_bool, char: __stkt_s_char, float: __stkt_s_dbl, double: __stkt_s_dbl, unsigned char: __stkt_s_uint, unsigned short: __stkt_s_uint, unsigned int: __stkt_s_uint, unsigned long: __stkt_s_uint, unsigned long long: __stkt_s_uint, default: __stkt_s_int)(x)\n");
        out = STKT_ADD(out, "static __attribute__((unused, noreturn)) void __stkt_stop(const char* file, int line, const char* msg) { fflush(stdout); fprintf(stderr, \"%s:%d: runtime error: %s\\n\", file, line, msg); exit(1); }\n");
        out = STKT_ADD(out, "static __attribute__((unused, noreturn)) void __stkt_stop_index(int64_t i, int64_t n, const char* file, int line) { char msg[96]; if (n == INT64_MAX) snprintf(msg, sizeof(msg), \"index %lld is out of range\", (long long)i); else snprintf(msg, sizeof(msg), \"index %lld is out of range, the size is %lld\", (long long)i, (long long)n); __stkt_stop(file, line, msg); }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) int64_t __stkt_at(int64_t i, int64_t n, const char* file, int line) { if (__builtin_expect(i < 0 || i >= n, 0)) __stkt_stop_index(i, n, file, line); return i; }\n");
        out = STKT_ADD(out, "#define STKT_COUNT(x) (__builtin_types_compatible_p(__typeof__(x), __typeof__(&(x)[0])) ? INT64_MAX : (int64_t)((sizeof(x) + 0) / sizeof((x)[0])))\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) int64_t __stkt_size(int64_t n, const char* file, int line) { if (n < 0) { char msg[64]; snprintf(msg, sizeof(msg), \"an array cannot have size %lld\", (long long)n); __stkt_stop(file, line, msg); } return n; }\n");
        out = STKT_ADD(out, "#define STKT_DIV(a, op, b, line) ({ __auto_type __a = (a); __auto_type __b = (b); if (_Generic(__b, float: 0, double: 0, default: 1) && __b == 0) __stkt_stop(STKT_FILE, line, \"division by zero\"); __a op __b; })\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) bool __stkt_same(const char* a, const char* b) { return strcmp(a ? a : \"\", b ? b : \"\") == 0; }\n");
        out = STKT_ADD(out, "#define STKT_EQ(a, b) ({ __auto_type __a = (a); __auto_type __b = (b); _Generic(__a, char*: 1, const char*: 1, default: 0) ? __stkt_same((const char*)(uintptr_t)__a, (const char*)(uintptr_t)__b) : __a == __b; })\n");
        return out;
}

char* get_runtime_slices() {
        char* out = "";
        out = STKT_ADD(out, "#define STKT_SLICE_DEFINE(TYPE, NAME) typedef struct { TYPE* data; size_t len; size_t cap; } __stkt_slice_buf_##NAME; typedef struct { __stkt_slice_buf_##NAME* buf; } NAME;\n");
        out = STKT_ADD(out, "STKT_SLICE_DEFINE(int8_t, stkt_slice_i8)\n");
        out = STKT_ADD(out, "STKT_SLICE_DEFINE(int16_t, stkt_slice_i16)\n");
        out = STKT_ADD(out, "STKT_SLICE_DEFINE(int32_t, stkt_slice_i32)\n");
        out = STKT_ADD(out, "STKT_SLICE_DEFINE(int64_t, stkt_slice_i64)\n");
        out = STKT_ADD(out, "STKT_SLICE_DEFINE(uint8_t, stkt_slice_u8)\n");
        out = STKT_ADD(out, "STKT_SLICE_DEFINE(uint16_t, stkt_slice_u16)\n");
        out = STKT_ADD(out, "STKT_SLICE_DEFINE(uint32_t, stkt_slice_u32)\n");
        out = STKT_ADD(out, "STKT_SLICE_DEFINE(uint64_t, stkt_slice_u64)\n");
        out = STKT_ADD(out, "STKT_SLICE_DEFINE(float, stkt_slice_f32)\n");
        out = STKT_ADD(out, "STKT_SLICE_DEFINE(double, stkt_slice_f64)\n");
        out = STKT_ADD(out, "STKT_SLICE_DEFINE(bool, stkt_slice_bool)\n");
        out = STKT_ADD(out, "STKT_SLICE_DEFINE(char, stkt_slice_char)\n");
        out = STKT_ADD(out, "STKT_SLICE_DEFINE(char*, stkt_slice_str)\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) int32_t __stkt_len_cstr(const void* s) { return s ? (int32_t)strlen((const char*)s) : 0; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) int32_t __stkt_len_list(const void* buf) { return buf ? (int32_t)*(const size_t*)((const char*)buf + sizeof(void*)) : 0; }\n");
        out = STKT_ADD(out, "#define STKT_LEN(x) ({ __auto_type __l = (x); void* __p; memcpy(&__p, &__l, sizeof(__p)); _Generic(__l, char*: __stkt_len_cstr, const char*: __stkt_len_cstr, default: __stkt_len_list)(__p); })\n");
        out = STKT_ADD(out, "#define STKT_ITEM(x, i, line) (*({ __auto_type __l = (x); int64_t __i = (i); __stkt_at(__i, (int64_t)__l.buf->len, STKT_FILE, line); &__l.buf->data[__i]; }))\n");
        out = STKT_ADD(out, "#define STKT_SLICE_INIT(s) do { (s).buf = malloc(sizeof(*((s).buf))); (s).buf->data = NULL; (s).buf->len = 0; (s).buf->cap = 0; } while(0)\n");
        out = STKT_ADD(out, "#define STKT_NEW_LIST(type) ({ type __n; STKT_SLICE_INIT(__n); __n; })\n");
        out = STKT_ADD(out, "#define STKT_SLICE_APPEND(s, val) do { __auto_type __val = (val); __auto_type __s = (s); if (__s.buf->len >= __s.buf->cap) { __s.buf->cap = (__s.buf->cap == 0) ? 4 : (__s.buf->cap * 2); __s.buf->data = realloc(__s.buf->data, __s.buf->cap * sizeof(*(__s.buf->data))); } __s.buf->data[__s.buf->len++] = __val; } while(0)\n");
        out = STKT_ADD(out, "#define STKT_SLICE_POP(s, line) ({ __auto_type __s = (s); if (__s.buf->len == 0) __stkt_stop(STKT_FILE, line, \"pop() on an empty list\"); __s.buf->data[--(__s.buf->len)]; })\n");
        out = STKT_ADD(out, "#define STKT_SLICE_LEN(s) ((int32_t)((s).buf->len))\n");
        return out;
}

char* get_runtime_error() {
        char* out = "";
        out = STKT_ADD(out, "static bool __attribute__((unused)) __stkt_has_error = false;\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) void __stkt_set_err() { __stkt_has_error = true; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) void __stkt_clear_err() { __stkt_has_error = false; }\n");
        return out;
}

char* get_runtime_strings() {
        char* out = "";
        out = STKT_ADD(out, "static inline __attribute__((unused)) char* stkt_str_concat(const char* s1, const char* s2) { if (!s1) s1 = \"\"; if (!s2) s2 = \"\"; size_t l1 = strlen(s1); size_t l2 = strlen(s2); char* r = (char*)malloc(l1 + l2 + 1); if (!r) return \"\"; memcpy(r, s1, l1); memcpy(r + l1, s2, l2); r[l1 + l2] = 0; return r; }\n");
        out = STKT_ADD(out, "#define __STKT_NUM(x) _Generic((x), char*: 0, const char*: 0, default: (x))\n");
        out = STKT_ADD(out, "#define STKT_ADD(a, b) ({ __auto_type __a = (a); __auto_type __b = (b); _Generic(__a, char*: stkt_str_concat((const char*)(uintptr_t)__a, (const char*)(uintptr_t)__b), const char*: stkt_str_concat((const char*)(uintptr_t)__a, (const char*)(uintptr_t)__b), default: __STKT_NUM(__a) + __STKT_NUM(__b)); })\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) char* stkt_str_slice(const char* s, int32_t start, int32_t end) { if (!s) return \"\"; int32_t l = (int32_t)strlen(s); if (start < 0) start = 0; if (end > l) end = l; if (start >= end) { char* e = (char*)malloc(1); e[0] = 0; return e; } int32_t sub_len = end - start; char* r = (char*)malloc(sub_len + 1); if (!r) return \"\"; memcpy(r, s + start, sub_len); r[sub_len] = 0; return r; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) stkt_slice_str stkt_str_split(const char* s, const char* sep) { stkt_slice_str res; STKT_SLICE_INIT(res); if (!s || !sep) return res; size_t sl = strlen(sep); if (sl == 0) { STKT_SLICE_APPEND(res, strdup(s)); return res; } const char* curr = s; const char* found; while ((found = strstr(curr, sep)) != NULL) { size_t pl = found - curr; char* p = (char*)malloc(pl + 1); memcpy(p, curr, pl); p[pl] = 0; STKT_SLICE_APPEND(res, p); curr = found + sl; } STKT_SLICE_APPEND(res, strdup(curr)); return res; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) char* stkt_str_trim(const char* s) { if (!s) return \"\"; while (isspace((unsigned char)*s)) s++; if (*s == 0) return strdup(\"\"); const char* end = s + strlen(s) - 1; while (end > s && isspace((unsigned char)*end)) end--; size_t l = end - s + 1; char* r = (char*)malloc(l + 1); memcpy(r, s, l); r[l] = 0; return r; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) bool stkt_str_contains(const char* s, const char* sub) { if (!s || !sub) return false; return strstr(s, sub) != NULL; }\n");
        return out;
}

char* get_runtime_io() {
        char* out = "";
        out = STKT_ADD(out, "static inline __attribute__((unused)) bool stkt_file_exists(const char* path) { if (!path) return false; FILE* f = fopen(path, \"r\"); if (f) { fclose(f); return true; } return false; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) bool stkt_file_write(const char* path, const char* content) { if (!path) return false; FILE* f = fopen(path, \"w\"); if (!f) return false; fputs(content ? content : \"\", f); fclose(f); return true; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) bool stkt_file_append(const char* path, const char* content) { if (!path) return false; FILE* f = fopen(path, \"a\"); if (!f) return false; fputs(content ? content : \"\", f); fclose(f); return true; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) int32_t stkt_file_size(const char* path) { if (!path) return -1; FILE* f = fopen(path, \"rb\"); if (!f) return -1; fseek(f, 0, SEEK_END); long s = ftell(f); fclose(f); return (int32_t)s; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) char* stkt_file_read(const char* path) { if (!path) return \"\"; FILE* f = fopen(path, \"rb\"); if (!f) return \"\"; fseek(f, 0, SEEK_END); long s = ftell(f); fseek(f, 0, SEEK_SET); char* b = (char*)malloc(s + 1); if (!b) { fclose(f); return \"\"; } size_t r = fread(b, 1, s, f); b[r] = 0; fclose(f); return b; }\n");
        return out;
}

char* get_runtime_hmap() {
        char* out = "";
        out = STKT_ADD(out, "typedef struct __stkt_map_entry_str_i32 { char* key; int32_t val; struct __stkt_map_entry_str_i32* next; } __stkt_map_entry_str_i32;\n");
        out = STKT_ADD(out, "typedef struct { __stkt_map_entry_str_i32* buckets[64]; int32_t size; } __stkt_map_str_i32;\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) uint32_t __stkt_hash_str(const char* s) { uint32_t h = 2166136261u; if (!s) return 0; while (*s) { h ^= (uint8_t)*s++; h *= 16777619u; } return h; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) __stkt_map_str_i32* __stkt_map_create_str_i32() { return (__stkt_map_str_i32*)calloc(1, sizeof(__stkt_map_str_i32)); }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) void __stkt_map_set_str_i32(__stkt_map_str_i32* m, const char* key, int32_t val) { if (!m || !key) return; uint32_t idx = __stkt_hash_str(key) % 64; __stkt_map_entry_str_i32* curr = m->buckets[idx]; while (curr) { if (strcmp(curr->key, key) == 0) { curr->val = val; return; } curr = curr->next; } __stkt_map_entry_str_i32* entry = (__stkt_map_entry_str_i32*)malloc(sizeof(__stkt_map_entry_str_i32)); entry->key = strdup(key); entry->val = val; entry->next = m->buckets[idx]; m->buckets[idx] = entry; m->size++; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) int32_t __stkt_map_get_str_i32(__stkt_map_str_i32* m, const char* key) { if (!m || !key) { __stkt_set_err(); return 0; } uint32_t idx = __stkt_hash_str(key) % 64; __stkt_map_entry_str_i32* curr = m->buckets[idx]; while (curr) { if (strcmp(curr->key, key) == 0) { return curr->val; } curr = curr->next; } __stkt_set_err(); return 0; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) bool __stkt_map_has_str_i32(__stkt_map_str_i32* m, const char* key) { if (!m || !key) return false; uint32_t idx = __stkt_hash_str(key) % 64; __stkt_map_entry_str_i32* curr = m->buckets[idx]; while (curr) { if (strcmp(curr->key, key) == 0) return true; curr = curr->next; } return false; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) stkt_slice_str __stkt_map_keys_str_i32(__stkt_map_str_i32* m) { stkt_slice_str res; STKT_SLICE_INIT(res); if (!m) return res; for (int i = 0; i < 64; i++) { __stkt_map_entry_str_i32* curr = m->buckets[i]; while (curr) { STKT_SLICE_APPEND(res, curr->key); curr = curr->next; } } return res; }\n");
        out = STKT_ADD(out, "typedef struct __stkt_map_entry_str_str { char* key; char* val; struct __stkt_map_entry_str_str* next; } __stkt_map_entry_str_str;\n");
        out = STKT_ADD(out, "typedef struct { __stkt_map_entry_str_str* buckets[64]; int32_t size; } __stkt_map_str_str;\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) __stkt_map_str_str* __stkt_map_create_str_str() { return (__stkt_map_str_str*)calloc(1, sizeof(__stkt_map_str_str)); }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) void __stkt_map_set_str_str(__stkt_map_str_str* m, const char* key, const char* val) { if (!m || !key) return; uint32_t idx = __stkt_hash_str(key) % 64; __stkt_map_entry_str_str* curr = m->buckets[idx]; while (curr) { if (strcmp(curr->key, key) == 0) { if (curr->val) free(curr->val); curr->val = val ? strdup(val) : strdup(\"\"); return; } curr = curr->next; } __stkt_map_entry_str_str* entry = (__stkt_map_entry_str_str*)malloc(sizeof(__stkt_map_entry_str_str)); entry->key = strdup(key); entry->val = val ? strdup(val) : strdup(\"\"); entry->next = m->buckets[idx]; m->buckets[idx] = entry; m->size++; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) char* __stkt_map_get_str_str(__stkt_map_str_str* m, const char* key) { if (!m || !key) { __stkt_set_err(); return \"\"; } uint32_t idx = __stkt_hash_str(key) % 64; __stkt_map_entry_str_str* curr = m->buckets[idx]; while (curr) { if (strcmp(curr->key, key) == 0) { return curr->val; } curr = curr->next; } __stkt_set_err(); return \"\"; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) bool __stkt_map_has_str_str(__stkt_map_str_str* m, const char* key) { if (!m || !key) return false; uint32_t idx = __stkt_hash_str(key) % 64; __stkt_map_entry_str_str* curr = m->buckets[idx]; while (curr) { if (strcmp(curr->key, key) == 0) return true; curr = curr->next; } return false; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) stkt_slice_str __stkt_map_keys_str_str(__stkt_map_str_str* m) { stkt_slice_str res; STKT_SLICE_INIT(res); if (!m) return res; for (int i = 0; i < 64; i++) { __stkt_map_entry_str_str* curr = m->buckets[i]; while (curr) { STKT_SLICE_APPEND(res, curr->key); curr = curr->next; } } return res; }\n");
        return out;
}

char* get_runtime_os() {
        char* out = "";
        out = STKT_ADD(out, "static inline __attribute__((unused)) int32_t stkt_args_count() { return (int32_t)__stkt_argc; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) stkt_slice_str stkt_get_args() { stkt_slice_str args; STKT_SLICE_INIT(args); for (int i = 0; i < __stkt_argc; i++) { STKT_SLICE_APPEND(args, __stkt_argv[i]); } return args; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) char* stkt_get_env(const char* key) { if (!key) return \"\"; char* v = getenv(key); return v ? v : (char*)\"\"; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) int32_t stkt_system(const char* cmd) { if (!cmd) return -1; return system(cmd); }\n");
        out = STKT_ADD(out, "#if defined(__APPLE__)\n");
        out = STKT_ADD(out, "extern int _NSGetExecutablePath(char* buf, uint32_t* size);\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) char* __stkt_exe_path() { char buf[4096]; uint32_t size = sizeof(buf); return _NSGetExecutablePath(buf, &size) == 0 ? realpath(buf, NULL) : NULL; }\n");
        out = STKT_ADD(out, "#else\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) char* __stkt_exe_path() { return realpath(\"/proc/self/exe\", NULL); }\n");
        out = STKT_ADD(out, "#endif\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) char* stkt_exe_dir() { char* path = __stkt_exe_path(); if (!path) return \"\"; char* slash = strrchr(path, '/'); if (slash) *slash = 0; return path; }\n");
        return out;
}

char* get_runtime_time() {
        char* out = "";
        out = STKT_ADD(out, "static inline __attribute__((unused)) int64_t stkt_time_now_ms() { struct timeval tv; gettimeofday(&tv, NULL); return ((int64_t)tv.tv_sec * 1000) + (tv.tv_usec / 1000); }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) int64_t stkt_time_now_us() { struct timeval tv; gettimeofday(&tv, NULL); return ((int64_t)tv.tv_sec * 1000000) + tv.tv_usec; }\n");
        out = STKT_ADD(out, "static inline __attribute__((unused)) void stkt_time_sleep_ms(int32_t ms) { if (ms > 0) usleep((useconds_t)ms * 1000); }\n");
        return out;
}

char* get_full_runtime() {
        char* r1 = get_runtime_core();
        char* r2 = get_runtime_slices();
        char* r3 = get_runtime_error();
        char* r4 = get_runtime_strings();
        char* r5 = get_runtime_io();
        char* r6 = get_runtime_hmap();
        char* r7 = get_runtime_os();
        char* r8 = get_runtime_time();
        return stkt_format("%s%s%s%s%s%s%s%s", STKT_STR(r1), STKT_STR(r2), STKT_STR(r3), STKT_STR(r4), STKT_STR(r5), STKT_STR(r6), STKT_STR(r7), STKT_STR(r8));
}


#undef STKT_FILE
#define STKT_FILE "compiler/main.stkt"
#undef STKT_FILE
#define STKT_FILE "compiler/diag.stkt"
int32_t diag_line(char* src, int32_t pos) {
        int32_t line = 1;
        int32_t i = 0;
        while ((bool)(i < pos)) {
        if ((bool)STKT_EQ(src[__stkt_at(i, STKT_COUNT(src), STKT_FILE, 10)], '\n')) {
        line = STKT_ADD(line, 1);
    }
        i = STKT_ADD(i, 1);
    }
        return line;
}

char* diag_format(char* path, char* src, int32_t pos, char* label, char* msg) {
        int32_t n = STKT_LEN(src);
        int32_t at = pos;
        if ((bool)(at >= n)) {
        at = n;
        while ((bool)((bool)(at > 0) && ((bool)((bool)((bool)((bool)STKT_EQ(src[__stkt_at(at - 1, STKT_COUNT(src), STKT_FILE, 26)], '\n') || (bool)STKT_EQ(src[__stkt_at(at - 1, STKT_COUNT(src), STKT_FILE, 26)], ' ')) || (bool)STKT_EQ(src[__stkt_at(at - 1, STKT_COUNT(src), STKT_FILE, 26)], '\t')) || (bool)STKT_EQ(src[__stkt_at(at - 1, STKT_COUNT(src), STKT_FILE, 26)], '\r'))))) {
        at = at - 1;
    }
    }
        int32_t line = 1;
        int32_t line_start = 0;
        int32_t i = 0;
        while ((bool)(i < at)) {
        if ((bool)STKT_EQ(src[__stkt_at(i, STKT_COUNT(src), STKT_FILE, 34)], '\n')) {
        line = STKT_ADD(line, 1);
        line_start = STKT_ADD(i, 1);
    }
        i = STKT_ADD(i, 1);
    }
        int32_t line_end = at;
        while ((bool)((bool)((bool)(line_end < n) && (bool)!STKT_EQ(src[__stkt_at(line_end, STKT_COUNT(src), STKT_FILE, 41)], '\n')) && (bool)!STKT_EQ(src[__stkt_at(line_end, STKT_COUNT(src), STKT_FILE, 41)], '\r'))) {
        line_end = STKT_ADD(line_end, 1);
    }
        char* pad = "";
        int32_t k = line_start;
        while ((bool)(k < at)) {
        if ((bool)STKT_EQ(src[__stkt_at(k, STKT_COUNT(src), STKT_FILE, 47)], '\t')) {
        pad = STKT_ADD(pad, "\t");
    } else {
        pad = STKT_ADD(pad, " ");
    }
        k = STKT_ADD(k, 1);
    }
        int32_t col = STKT_ADD(at - line_start, 1);
        char* line_text = stkt_str_slice(src, line_start, line_end);
        char* place = stkt_format("%s:%s:%s", STKT_STR(path), STKT_STR(line), STKT_STR(col));
        if ((bool)STKT_EQ(STKT_LEN(path), 0)) {
        place = stkt_format("line %s:%s", STKT_STR(line), STKT_STR(col));
    }
        return stkt_format("%s: %s: %s\n    %s\n    %s^", STKT_STR(place), STKT_STR(label), STKT_STR(msg), STKT_STR(line_text), STKT_STR(pad));
}


#undef STKT_FILE
#define STKT_FILE "compiler/main.stkt"
#undef STKT_FILE
#define STKT_FILE "compiler/lexer.stkt"
bool is_digit(char c) {
        if ((bool)((bool)(c >= '0') && (bool)(c <= '9'))) {
        return ((bool)1);
    }
        return ((bool)0);
}

bool is_alpha(char c) {
        if ((bool)((bool)(((bool)((bool)(c >= 'a') && (bool)(c <= 'z'))) || ((bool)((bool)(c >= 'A') && (bool)(c <= 'Z')))) || ((bool)STKT_EQ(c, '_')))) {
        return ((bool)1);
    }
        return ((bool)0);
}

bool is_primitive_type(char* word) {
        if ((bool)((bool)((bool)((bool)STKT_EQ(word, "i8") || (bool)STKT_EQ(word, "i16")) || (bool)STKT_EQ(word, "i32")) || (bool)STKT_EQ(word, "i64"))) {
        return ((bool)1);
    }
        if ((bool)((bool)((bool)((bool)STKT_EQ(word, "u8") || (bool)STKT_EQ(word, "u16")) || (bool)STKT_EQ(word, "u32")) || (bool)STKT_EQ(word, "u64"))) {
        return ((bool)1);
    }
        if ((bool)((bool)((bool)((bool)((bool)STKT_EQ(word, "f32") || (bool)STKT_EQ(word, "f64")) || (bool)STKT_EQ(word, "bool")) || (bool)STKT_EQ(word, "str")) || (bool)STKT_EQ(word, "char"))) {
        return ((bool)1);
    }
        if ((bool)((bool)STKT_EQ(word, "int") || (bool)STKT_EQ(word, "float"))) {
        return ((bool)1);
    }
        return ((bool)0);
}

int32_t skip_whitespace(char* src, int32_t start) {
        int32_t p = start;
        int32_t n = STKT_LEN(src);
        while ((bool)(p < n)) {
        char ch = src[__stkt_at(p, STKT_COUNT(src), STKT_FILE, 29)];
        if ((bool)((bool)((bool)((bool)STKT_EQ(ch, ' ') || (bool)STKT_EQ(ch, '\t')) || (bool)STKT_EQ(ch, '\n')) || (bool)STKT_EQ(ch, '\r'))) {
        p = STKT_ADD(p, 1);
    } else {
        if ((bool)((bool)((bool)STKT_EQ(ch, '/') && (bool)(STKT_ADD(p, 1) < n)) && (bool)STKT_EQ(src[__stkt_at(STKT_ADD(p, 1), STKT_COUNT(src), STKT_FILE, 33)], '/'))) {
        p = STKT_ADD(p, 2);
        while ((bool)((bool)(p < n) && (bool)!STKT_EQ(src[__stkt_at(p, STKT_COUNT(src), STKT_FILE, 35)], '\n'))) {
        p = STKT_ADD(p, 1);
    }
    } else {
        if ((bool)((bool)((bool)STKT_EQ(ch, '/') && (bool)(STKT_ADD(p, 1) < n)) && (bool)STKT_EQ(src[__stkt_at(STKT_ADD(p, 1), STKT_COUNT(src), STKT_FILE, 39)], '*'))) {
        int32_t close = STKT_ADD(p, 2);
        while ((bool)((bool)(STKT_ADD(close, 1) < n) && ((bool)(!((bool)((bool)STKT_EQ(src[__stkt_at(close, STKT_COUNT(src), STKT_FILE, 41)], '*') && (bool)STKT_EQ(src[__stkt_at(STKT_ADD(close, 1), STKT_COUNT(src), STKT_FILE, 41)], '/'))))))) {
        close = STKT_ADD(close, 1);
    }
        if ((bool)(STKT_ADD(close, 1) >= n)) {
        return p;
    }
        p = STKT_ADD(close, 2);
    } else {
        return p;
    }
    }
    }
    }
        return p;
}

TokenKind check_keyword(char* word) {
        if ((bool)STKT_EQ(word, "let")) {
        return TokenKind_TokLet;
    }
        if ((bool)((bool)((bool)STKT_EQ(word, "fn") || (bool)STKT_EQ(word, "proc")) || (bool)STKT_EQ(word, "procedure"))) {
        return TokenKind_TokProc;
    }
        if ((bool)STKT_EQ(word, "if")) {
        return TokenKind_TokIf;
    }
        if ((bool)STKT_EQ(word, "else")) {
        return TokenKind_TokElse;
    }
        if ((bool)STKT_EQ(word, "while")) {
        return TokenKind_TokWhile;
    }
        if ((bool)STKT_EQ(word, "return")) {
        return TokenKind_TokReturn;
    }
        if ((bool)STKT_EQ(word, "onscreen")) {
        return TokenKind_TokOnscreen;
    }
        if ((bool)STKT_EQ(word, "break")) {
        return TokenKind_TokBreak;
    }
        if ((bool)STKT_EQ(word, "continue")) {
        return TokenKind_TokContinue;
    }
        if ((bool)STKT_EQ(word, "const")) {
        return TokenKind_TokConst;
    }
        if ((bool)((bool)STKT_EQ(word, "onkey") || (bool)STKT_EQ(word, "scan"))) {
        return TokenKind_TokOnkey;
    }
        if ((bool)STKT_EQ(word, "for")) {
        return TokenKind_TokFor;
    }
        if ((bool)STKT_EQ(word, "loop")) {
        return TokenKind_TokLoop;
    }
        if ((bool)STKT_EQ(word, "step")) {
        return TokenKind_TokStep;
    }
        if ((bool)STKT_EQ(word, "in")) {
        return TokenKind_TokIn;
    }
        if ((bool)STKT_EQ(word, "match")) {
        return TokenKind_TokMatch;
    }
        if ((bool)STKT_EQ(word, "case")) {
        return TokenKind_TokCase;
    }
        if ((bool)STKT_EQ(word, "default")) {
        return TokenKind_TokDefault;
    }
        if ((bool)STKT_EQ(word, "L")) {
        return TokenKind_TokLambda;
    }
        if ((bool)STKT_EQ(word, "true")) {
        return TokenKind_TokTrue;
    }
        if ((bool)STKT_EQ(word, "false")) {
        return TokenKind_TokFalse;
    }
        if ((bool)((bool)STKT_EQ(word, "type") || (bool)STKT_EQ(word, "struct"))) {
        return TokenKind_TokType;
    }
        if ((bool)STKT_EQ(word, "enum")) {
        return TokenKind_TokEnum;
    }
        if ((bool)STKT_EQ(word, "pop")) {
        return TokenKind_TokPop;
    }
        if ((bool)STKT_EQ(word, "len")) {
        return TokenKind_TokLen;
    }
        if ((bool)STKT_EQ(word, "append")) {
        return TokenKind_TokAppend;
    }
        if ((bool)STKT_EQ(word, "hmap")) {
        return TokenKind_TokHMap;
    }
        if ((bool)((bool)STKT_EQ(word, "incl") || (bool)STKT_EQ(word, "sync"))) {
        return TokenKind_TokSync;
    }
        if ((bool)STKT_EQ(word, "export")) {
        return TokenKind_TokExport;
    }
        if ((bool)STKT_EQ(word, "as")) {
        return TokenKind_TokAs;
    }
        return TokenKind_TokIdent;
}

Token next_token(char* src, int32_t start) {
        int32_t p = skip_whitespace(src, start);
        int32_t n = STKT_LEN(src);
        int32_t at = p;
        if ((bool)(p >= n)) {
        return (Token){TokenKind_TokEof, 0, 0.0, "", p, at};
    }
        char ch = src[__stkt_at(p, STKT_COUNT(src), STKT_FILE, 161)];
        char quote_char = '"';
        char chr_char = ((char)(39));
        char esc_char = '\\';
        if ((bool)STKT_EQ(ch, quote_char)) {
        int32_t str_start = p;
        p = STKT_ADD(p, 1);
        while ((bool)((bool)(p < n) && (bool)!STKT_EQ(src[__stkt_at(p, STKT_COUNT(src), STKT_FILE, 170)], quote_char))) {
        if ((bool)((bool)STKT_EQ(src[__stkt_at(p, STKT_COUNT(src), STKT_FILE, 171)], esc_char) && (bool)(STKT_ADD(p, 1) < n))) {
        p = STKT_ADD(p, 2);
    } else {
        p = STKT_ADD(p, 1);
    }
    }
        if ((bool)(p >= n)) {
        return (Token){TokenKind_TokUnknown, 0, 0.0, "a string that is never closed", n, at};
    }
        p = STKT_ADD(p, 1);
        char* str_literal = stkt_str_slice(src, str_start, p);
        return (Token){TokenKind_TokStr, 0, 0.0, str_literal, p, at};
    }
        if ((bool)STKT_EQ(ch, chr_char)) {
        int32_t chr_start = p;
        p = STKT_ADD(p, 1);
        while ((bool)((bool)((bool)(p < n) && (bool)!STKT_EQ(src[__stkt_at(p, STKT_COUNT(src), STKT_FILE, 187)], chr_char)) && (bool)!STKT_EQ(src[__stkt_at(p, STKT_COUNT(src), STKT_FILE, 187)], '\n'))) {
        if ((bool)((bool)STKT_EQ(src[__stkt_at(p, STKT_COUNT(src), STKT_FILE, 188)], esc_char) && (bool)(STKT_ADD(p, 1) < n))) {
        p = STKT_ADD(p, 2);
    } else {
        p = STKT_ADD(p, 1);
    }
    }
        if ((bool)((bool)(p >= n) || (bool)!STKT_EQ(src[__stkt_at(p, STKT_COUNT(src), STKT_FILE, 194)], chr_char))) {
        return (Token){TokenKind_TokUnknown, 0, 0.0, "a character that is never closed", n, at};
    }
        p = STKT_ADD(p, 1);
        char* chr_literal = stkt_str_slice(src, chr_start, p);
        return (Token){TokenKind_TokChar, 0, 0.0, chr_literal, p, at};
    }
        if (is_digit(ch)) {
        int32_t num_start = p;
        int32_t num = 0;
        while ((bool)((bool)(p < n) && is_digit(src[__stkt_at(p, STKT_COUNT(src), STKT_FILE, 206)]))) {
        num = STKT_ADD((num * 10), (src[__stkt_at(p, STKT_COUNT(src), STKT_FILE, 207)] - '0'));
        p = STKT_ADD(p, 1);
    }
        if ((bool)((bool)((bool)(p < n) && (bool)STKT_EQ(src[__stkt_at(p, STKT_COUNT(src), STKT_FILE, 210)], '.')) && ((bool)((bool)(STKT_ADD(p, 1) < n) && is_digit(src[__stkt_at(STKT_ADD(p, 1), STKT_COUNT(src), STKT_FILE, 210)]))))) {
        p = STKT_ADD(p, 1);
        float frac = 0.0;
        float place = 0.1;
        while ((bool)((bool)(p < n) && is_digit(src[__stkt_at(p, STKT_COUNT(src), STKT_FILE, 215)]))) {
        float d_val = ((float)((src[__stkt_at(p, STKT_COUNT(src), STKT_FILE, 216)] - '0')));
        frac = STKT_ADD(frac, (d_val * place));
        place = place * 0.1;
        p = STKT_ADD(p, 1);
    }
        float f_num = ((float)(num));
        float fval = STKT_ADD(f_num, frac);
        char* float_str = stkt_str_slice(src, num_start, p);
        return (Token){TokenKind_TokFloat, 0, fval, float_str, p, at};
    }
        if ((bool)((bool)(p < n) && is_alpha(src[__stkt_at(p, STKT_COUNT(src), STKT_FILE, 226)]))) {
        while ((bool)((bool)(p < n) && ((bool)(is_alpha(src[__stkt_at(p, STKT_COUNT(src), STKT_FILE, 227)]) || is_digit(src[__stkt_at(p, STKT_COUNT(src), STKT_FILE, 227)]))))) {
        p = STKT_ADD(p, 1);
    }
        char* not_num = stkt_str_slice(src, num_start, p);
        return (Token){TokenKind_TokUnknown, 0, 0.0, STKT_ADD(STKT_ADD("'", not_num), "', which is not a number"), p, at};
    }
        char* num_str = stkt_str_slice(src, num_start, p);
        return (Token){TokenKind_TokInt, num, 0.0, num_str, p, at};
    }
        if (is_alpha(ch)) {
        int32_t word_start = p;
        while ((bool)((bool)(p < n) && ((bool)(is_alpha(src[__stkt_at(p, STKT_COUNT(src), STKT_FILE, 239)]) || is_digit(src[__stkt_at(p, STKT_COUNT(src), STKT_FILE, 239)]))))) {
        p = STKT_ADD(p, 1);
    }
        char* word = stkt_str_slice(src, word_start, p);
        if ((bool)((bool)((bool)STKT_EQ(word, "isok") && (bool)(p < n)) && (bool)STKT_EQ(src[__stkt_at(p, STKT_COUNT(src), STKT_FILE, 243)], '?'))) {
        p = STKT_ADD(p, 1);
        return (Token){TokenKind_TokIsok, 0, 0.0, STKT_ADD("isok", "?"), p, at};
    }
        TokenKind kind = check_keyword(word);
        return (Token){kind, 0, 0.0, word, p, at};
    }
        if ((bool)(STKT_ADD(p, 1) < n)) {
        char next_ch = src[__stkt_at(STKT_ADD(p, 1), STKT_COUNT(src), STKT_FILE, 254)];
        if ((bool)((bool)STKT_EQ(ch, '=') && (bool)STKT_EQ(next_ch, '='))) {
        return (Token){TokenKind_TokEq, 0, 0.0, "==", STKT_ADD(p, 2), at};
    }
        if ((bool)((bool)STKT_EQ(ch, '!') && (bool)STKT_EQ(next_ch, '='))) {
        return (Token){TokenKind_TokNe, 0, 0.0, "!=", STKT_ADD(p, 2), at};
    }
        if ((bool)((bool)STKT_EQ(ch, '<') && (bool)STKT_EQ(next_ch, '='))) {
        return (Token){TokenKind_TokLe, 0, 0.0, "<=", STKT_ADD(p, 2), at};
    }
        if ((bool)((bool)STKT_EQ(ch, '>') && (bool)STKT_EQ(next_ch, '='))) {
        return (Token){TokenKind_TokGe, 0, 0.0, ">=", STKT_ADD(p, 2), at};
    }
        if ((bool)((bool)STKT_EQ(ch, '&') && (bool)STKT_EQ(next_ch, '&'))) {
        return (Token){TokenKind_TokAnd, 0, 0.0, "&&", STKT_ADD(p, 2), at};
    }
        if ((bool)((bool)STKT_EQ(ch, '<') && (bool)STKT_EQ(next_ch, '<'))) {
        return (Token){TokenKind_TokShl, 0, 0.0, "<<", STKT_ADD(p, 2), at};
    }
        if ((bool)((bool)STKT_EQ(ch, '>') && (bool)STKT_EQ(next_ch, '>'))) {
        return (Token){TokenKind_TokShr, 0, 0.0, ">>", STKT_ADD(p, 2), at};
    }
        if ((bool)((bool)STKT_EQ(ch, '/') && (bool)STKT_EQ(next_ch, '*'))) {
        return (Token){TokenKind_TokUnknown, 0, 0.0, "a comment that is never closed", n, at};
    }
        if ((bool)((bool)STKT_EQ(ch, '|') && (bool)STKT_EQ(next_ch, '|'))) {
        return (Token){TokenKind_TokOr, 0, 0.0, "||", STKT_ADD(p, 2), at};
    }
    }
        if ((bool)STKT_EQ(ch, '+')) {
        return (Token){TokenKind_TokPlus, 0, 0.0, "+", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, '-')) {
        return (Token){TokenKind_TokMinus, 0, 0.0, "-", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, '*')) {
        return (Token){TokenKind_TokStar, 0, 0.0, "*", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, '/')) {
        return (Token){TokenKind_TokSlash, 0, 0.0, "/", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, '=')) {
        return (Token){TokenKind_TokAssign, 0, 0.0, "=", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, '<')) {
        return (Token){TokenKind_TokLt, 0, 0.0, "<", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, '>')) {
        return (Token){TokenKind_TokGt, 0, 0.0, ">", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, '!')) {
        return (Token){TokenKind_TokNot, 0, 0.0, "!", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, ':')) {
        return (Token){TokenKind_TokColon, 0, 0.0, ":", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, ',')) {
        return (Token){TokenKind_TokComma, 0, 0.0, ",", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, ';')) {
        return (Token){TokenKind_TokSemicolon, 0, 0.0, ";", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, '(')) {
        return (Token){TokenKind_TokLParen, 0, 0.0, "(", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, ')')) {
        return (Token){TokenKind_TokRParen, 0, 0.0, ")", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, '{')) {
        return (Token){TokenKind_TokLBrace, 0, 0.0, "{", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, '}')) {
        return (Token){TokenKind_TokRBrace, 0, 0.0, "}", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, '[')) {
        return (Token){TokenKind_TokLBracket, 0, 0.0, "[", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, ']')) {
        return (Token){TokenKind_TokRBracket, 0, 0.0, "]", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, '?')) {
        return (Token){TokenKind_TokQuestion, 0, 0.0, "?", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, '.')) {
        return (Token){TokenKind_TokDot, 0, 0.0, ".", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, '%')) {
        return (Token){TokenKind_TokPercent, 0, 0.0, "%", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, '&')) {
        return (Token){TokenKind_TokAmp, 0, 0.0, "&", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, '|')) {
        return (Token){TokenKind_TokPipe, 0, 0.0, "|", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, '^')) {
        return (Token){TokenKind_TokCaret, 0, 0.0, "^", STKT_ADD(p, 1), at};
    }
        if ((bool)STKT_EQ(ch, '~')) {
        return (Token){TokenKind_TokTilde, 0, 0.0, "~", STKT_ADD(p, 1), at};
    }
        char* found = stkt_str_slice(src, p, STKT_ADD(p, 1));
        return (Token){TokenKind_TokUnknown, 0, 0.0, STKT_ADD(STKT_ADD("'", found), "'"), STKT_ADD(p, 1), at};
}

char* token_name(Token tok) {
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokEof)) {
        return "the end of the file";
    }
        if ((bool)((bool)((bool)STKT_EQ(tok.kind, TokenKind_TokUnknown) || (bool)STKT_EQ(tok.kind, TokenKind_TokStr)) || (bool)STKT_EQ(tok.kind, TokenKind_TokChar))) {
        return tok.text;
    }
        return STKT_ADD(STKT_ADD("'", tok.text), "'");
}

bool is_word(char* text) {
        return (bool)((bool)(STKT_LEN(text) > 0) && is_alpha(text[__stkt_at(0, STKT_COUNT(text), STKT_FILE, 309)]));
}

bool starts_value(TokenKind kind) {
        if ((bool)((bool)((bool)((bool)((bool)STKT_EQ(kind, TokenKind_TokIdent) || (bool)STKT_EQ(kind, TokenKind_TokInt)) || (bool)STKT_EQ(kind, TokenKind_TokFloat)) || (bool)STKT_EQ(kind, TokenKind_TokStr)) || (bool)STKT_EQ(kind, TokenKind_TokChar))) {
        return ((bool)1);
    }
        if ((bool)((bool)((bool)((bool)((bool)STKT_EQ(kind, TokenKind_TokTrue) || (bool)STKT_EQ(kind, TokenKind_TokFalse)) || (bool)STKT_EQ(kind, TokenKind_TokLParen)) || (bool)STKT_EQ(kind, TokenKind_TokLBracket)) || (bool)STKT_EQ(kind, TokenKind_TokLambda))) {
        return ((bool)1);
    }
        if ((bool)((bool)((bool)STKT_EQ(kind, TokenKind_TokNot) || (bool)STKT_EQ(kind, TokenKind_TokMinus)) || (bool)STKT_EQ(kind, TokenKind_TokTilde))) {
        return ((bool)1);
    }
        return (bool)((bool)((bool)STKT_EQ(kind, TokenKind_TokLen) || (bool)STKT_EQ(kind, TokenKind_TokPop)) || (bool)STKT_EQ(kind, TokenKind_TokOnkey));
}

bool is_valid_interp_var(char* var_expr) {
        int32_t vn = STKT_LEN(var_expr);
        if ((bool)STKT_EQ(vn, 0)) {
        return ((bool)0);
    }
        bool has_operand = ((bool)0);
        int32_t k = 0;
        while ((bool)(k < vn)) {
        char ch = var_expr[__stkt_at(k, STKT_COUNT(var_expr), STKT_FILE, 335)];
        if (((bool)(!((bool)((bool)((bool)((bool)((bool)((bool)((bool)((bool)((bool)((bool)((bool)(((bool)((bool)(ch >= 'a') && (bool)(ch <= 'z'))) || ((bool)((bool)(ch >= 'A') && (bool)(ch <= 'Z')))) || ((bool)((bool)(ch >= '0') && (bool)(ch <= '9')))) || (bool)STKT_EQ(ch, '_')) || (bool)STKT_EQ(ch, '.')) || (bool)STKT_EQ(ch, ' ')) || (bool)STKT_EQ(ch, '+')) || (bool)STKT_EQ(ch, '-')) || (bool)STKT_EQ(ch, '*')) || (bool)STKT_EQ(ch, '/')) || (bool)STKT_EQ(ch, '(')) || (bool)STKT_EQ(ch, ')')))))) {
        return ((bool)0);
    }
        if ((bool)(is_alpha(ch) || is_digit(ch))) {
        has_operand = ((bool)1);
    }
        k = STKT_ADD(k, 1);
    }
        return has_operand;
}


#undef STKT_FILE
#define STKT_FILE "compiler/main.stkt"
#undef STKT_FILE
#define STKT_FILE "compiler/codegen.stkt"
char* to_c_type(char* stkt_t) {
        if ((bool)((bool)((bool)(STKT_LEN(stkt_t) >= 3) && (bool)STKT_EQ(stkt_t[__stkt_at(0, STKT_COUNT(stkt_t), STKT_FILE, 9)], '[')) && (bool)STKT_EQ(stkt_t[__stkt_at(STKT_LEN(stkt_t) - 1, STKT_COUNT(stkt_t), STKT_FILE, 9)], ']'))) {
        return to_slice_c_type(stkt_str_slice(stkt_t, 1, (STKT_LEN(stkt_t) - 1)));
    }
        if ((bool)STKT_EQ(stkt_t, "i8")) {
        return "int8_t";
    }
        if ((bool)STKT_EQ(stkt_t, "i16")) {
        return "int16_t";
    }
        if ((bool)((bool)STKT_EQ(stkt_t, "i32") || (bool)STKT_EQ(stkt_t, "int"))) {
        return "int32_t";
    }
        if ((bool)STKT_EQ(stkt_t, "i64")) {
        return "int64_t";
    }
        if ((bool)STKT_EQ(stkt_t, "u8")) {
        return "uint8_t";
    }
        if ((bool)STKT_EQ(stkt_t, "u16")) {
        return "uint16_t";
    }
        if ((bool)STKT_EQ(stkt_t, "u32")) {
        return "uint32_t";
    }
        if ((bool)STKT_EQ(stkt_t, "u64")) {
        return "uint64_t";
    }
        if ((bool)((bool)STKT_EQ(stkt_t, "f32") || (bool)STKT_EQ(stkt_t, "float"))) {
        return "float";
    }
        if ((bool)STKT_EQ(stkt_t, "f64")) {
        return "double";
    }
        if ((bool)STKT_EQ(stkt_t, "bool")) {
        return "bool";
    }
        if ((bool)STKT_EQ(stkt_t, "str")) {
        return "char*";
    }
        if ((bool)STKT_EQ(stkt_t, "void")) {
        return "void";
    }
        return stkt_t;
}

RuntimeFeatures detect_features(char* code) {
        bool f_strings = (bool)((bool)((bool)((bool)(stkt_str_contains(code, "stkt_str_") || stkt_str_contains(code, "STKT_ADD(")) || stkt_str_contains(code, ".trim(")) || stkt_str_contains(code, ".split(")) || stkt_str_contains(code, ".contains("));
        bool f_hmap = (bool)(stkt_str_contains(code, "__stkt_map_") || stkt_str_contains(code, "hmap["));
        bool f_error = (bool)((bool)((bool)(stkt_str_contains(code, "__stkt_") || stkt_str_contains(code, "isok?")) || stkt_str_contains(code, ".or(")) || f_hmap);
        bool f_slices = (bool)((bool)((bool)((bool)((bool)((bool)((bool)(stkt_str_contains(code, "stkt_slice_") || stkt_str_contains(code, "STKT_SLICE_")) || stkt_str_contains(code, "STKT_LEN(")) || stkt_str_contains(code, "append(")) || stkt_str_contains(code, "pop(")) || stkt_str_contains(code, "len(")) || f_hmap) || f_strings);
        bool f_io = (bool)((bool)((bool)((bool)((bool)(stkt_str_contains(code, "stkt_file_") || stkt_str_contains(code, "file_exists")) || stkt_str_contains(code, "read_text")) || stkt_str_contains(code, "write_text")) || stkt_str_contains(code, "append_text")) || stkt_str_contains(code, "file_size"));
        bool f_os = (bool)((bool)((bool)((bool)((bool)((bool)(stkt_str_contains(code, "stkt_args_") || stkt_str_contains(code, "stkt_get_args")) || stkt_str_contains(code, "stkt_get_env")) || stkt_str_contains(code, "arg_count")) || stkt_str_contains(code, "stkt_exe_dir")) || stkt_str_contains(code, "exe_dir")) || stkt_str_contains(code, "get_args"));
        bool f_time = (bool)((bool)(stkt_str_contains(code, "stkt_time_") || stkt_str_contains(code, "time_now")) || stkt_str_contains(code, "time_sleep"));
        return (RuntimeFeatures){f_slices, f_strings, f_hmap, f_io, f_os, f_error, f_time};
}

bool is_c_number(char* c_type) {
        char* numbers = " int8_t int16_t int32_t int64_t uint8_t uint16_t uint32_t uint64_t float double bool char ";
        return stkt_str_contains(numbers, STKT_ADD(STKT_ADD(" ", c_type), " "));
}

char* gen_default(char* c_type) {
        if (is_c_number(c_type)) {
        return "0";
    }
        if ((bool)STKT_EQ(c_type, "char*")) {
        return "\"\"";
    }
        if ((bool)STKT_EQ(c_type, "__stkt_map_str_i32*")) {
        return "__stkt_map_create_str_i32()";
    }
        if ((bool)STKT_EQ(c_type, "__stkt_map_str_str*")) {
        return "__stkt_map_create_str_str()";
    }
        if ((bool)((bool)(STKT_LEN(c_type) > 11) && (bool)STKT_EQ(stkt_str_slice(c_type, 0, 11), "stkt_slice_"))) {
        return stkt_format("STKT_NEW_LIST(%s)", STKT_STR(c_type));
    }
        return stkt_format("__stkt_new_%s()", STKT_STR(c_type));
}

char* gen_let(LetNode node) {
        char* id = node.name;
        char* val = node.val;
        char* t = node.type_name;
        char* c_t = to_c_type(t);
        if ((bool)STKT_EQ(STKT_LEN(val), 0)) {
        char* first = gen_default(c_t);
        return stkt_format("    %s %s = %s;", STKT_STR(c_t), STKT_STR(id), STKT_STR(first));
    }
        return stkt_format("    %s %s = %s;", STKT_STR(c_t), STKT_STR(id), STKT_STR(val));
}

char* gen_assign(AssignNode node) {
        char* id = node.name;
        char* val = node.val;
        return stkt_format("    %s = %s;", STKT_STR(id), STKT_STR(val));
}

char* gen_if(IfNode node) {
        char* cond = node.cond;
        char* b = node.body;
        if ((bool)(STKT_LEN(node.else_body) > 0)) {
        char* eb = node.else_body;
        return stkt_format("    if (%s) {\n%s    } else {\n%s    }", STKT_STR(cond), STKT_STR(b), STKT_STR(eb));
    }
        return stkt_format("    if (%s) {\n%s    }", STKT_STR(cond), STKT_STR(b));
}

char* gen_while(WhileNode node) {
        char* cond = node.cond;
        char* b = node.body;
        return stkt_format("    while (%s) {\n%s    }", STKT_STR(cond), STKT_STR(b));
}

char* gen_print(PrintNode node) {
        char* val = node.val;
        if ((bool)((bool)(STKT_LEN(val) >= 12) && (bool)STKT_EQ(stkt_str_slice(val, 0, 12), "stkt_format("))) {
        return stkt_format("    printf(\"%%s\\n\", %s);", STKT_STR(val));
    }
        return stkt_format("    printf(\"%%s\\n\", STKT_STR(%s));", STKT_STR(val));
}

char* gen_return(ReturnNode node) {
        if ((bool)(STKT_LEN(node.val) > 0)) {
        return stkt_format("    return %s;", STKT_STR(node.val));
    }
        return "    return;";
}

char* gen_proc(ProcNode node) {
        char* c_ret = to_c_type(node.ret_type);
        return stkt_format("%s %s(%s) {\n%s}\n", STKT_STR(c_ret), STKT_STR(node.name), STKT_STR(node.params), STKT_STR(node.body));
}

char* gen_break(BreakNode node) {
        return "    break;";
}

char* gen_continue(ContinueNode node) {
        return "    continue;";
}

char* gen_const(ConstNode node) {
        char* name = node.name;
        char* type_name = node.type_name;
        char* c_type = to_c_type(type_name);
        char* val = node.val;
        return stkt_format("    const %s %s = %s;", STKT_STR(c_type), STKT_STR(name), STKT_STR(val));
}

char* gen_array_decl(ArrayDeclNode node) {
        char* name = node.name;
        char* size = node.size;
        char* type_str = node.type_name;
        char* c_type = to_c_type(type_str);
        char* elements = node.element;
        if ((bool)(STKT_LEN(elements) > 0)) {
        return stkt_format("    %s %s[%s] = %s;", STKT_STR(c_type), STKT_STR(name), STKT_STR(size), STKT_STR(elements));
    }
        if (is_c_number(c_type)) {
        return stkt_format("    %s %s[%s];\n    memset(%s, 0, sizeof(%s));", STKT_STR(c_type), STKT_STR(name), STKT_STR(size), STKT_STR(name), STKT_STR(name));
    }
        char* first = gen_default(c_type);
        return stkt_format("    %s %s[%s];\n    for (int64_t __i = 0; __i < STKT_COUNT(%s); __i++) %s[__i] = %s;", STKT_STR(c_type), STKT_STR(name), STKT_STR(size), STKT_STR(name), STKT_STR(name), STKT_STR(first));
}

char* gen_cast(CastNode node) {
        char* c_type = to_c_type(node.target_type);
        return stkt_format("((%s)(%s))", STKT_STR(c_type), STKT_STR(node.val));
}

char* gen_interpolate(InterpolatedStrNode node) {
        char* fmt = node.fmt_str;
        char* args = node.arg_str;
        if ((bool)(STKT_LEN(args) > 0)) {
        return stkt_format("stkt_format(%s, %s)", STKT_STR(fmt), STKT_STR(args));
    }
        return stkt_format("stkt_format(%s)", STKT_STR(fmt));
}

char* gen_for(ForNode node) {
        char* init = node.init;
        char* cond = node.cond;
        char* iter = node.iter;
        char* b = node.body;
        return stkt_format("    for (%s; %s; %s) {\n%s    }", STKT_STR(init), STKT_STR(cond), STKT_STR(iter), STKT_STR(b));
}

char* gen_loop(LoopNode node) {
        char* times = node.times;
        char* s = node.step_val;
        char* b = node.body;
        return stkt_format("    for (int32_t __stkt_n = 0; __stkt_n < %s; __stkt_n = __stkt_n + %s) {\n%s    }", STKT_STR(times), STKT_STR(s), STKT_STR(b));
}

char* gen_for_in(ForinNode node) {
        char* ident = node.ident;
        char* collection = node.collection;
        char* b = node.body;
        char* head = stkt_format("    for (int32_t __stkt_i = 0; __stkt_i < STKT_LEN(__stkt_list); __stkt_i++) {\n        __auto_type %s = __stkt_list.buf->data[__stkt_i];\n", STKT_STR(ident));
        return stkt_format("    {\n    __auto_type __stkt_list = %s;\n%s%s    }\n    }", STKT_STR(collection), STKT_STR(head), STKT_STR(b));
}

char* gen_ternary(TernaryNode node) {
        char* cond = node.cond;
        char* true_str = node.true_block;
        char* false_str = node.false_block;
        return stkt_format("((%s) ? (%s) : (%s))", STKT_STR(cond), STKT_STR(true_str), STKT_STR(false_str));
}

char* gen_unary(UnaryNode node) {
        char* operand = node.operand;
        char* ops = node.ops;
        if ((bool)STKT_EQ(ops, "!")) {
        return stkt_format("((bool)(!%s))", STKT_STR(operand));
    }
        return stkt_format("(%s%s)", STKT_STR(ops), STKT_STR(operand));
}

char* gen_lambda(LambdaNode node) {
        char* id = node.id;
        char* return_type = to_c_type(node.ret_type);
        char* params_str = node.params;
        char* b = node.body;
        return stkt_format("static %s __lambda_%s(%s) {\n%s}\n", STKT_STR(return_type), STKT_STR(id), STKT_STR(params_str), STKT_STR(b));
}

char* gen_case(CaseNode node) {
        char* b = node.body;
        if ((bool)(node.is_default || (bool)STKT_EQ(node.target, "_"))) {
        return stkt_format("        default: {\n%s            break;\n        }\n", STKT_STR(b));
    }
        char* t = node.target;
        return stkt_format("        case %s: {\n%s            break;\n        }\n", STKT_STR(t), STKT_STR(b));
}

char* gen_match(MatchNode node) {
        char* cond = node.cond;
        char* cases_code = node.cases_code;
        return stkt_format("    switch (%s) {\n%s    }", STKT_STR(cond), STKT_STR(cases_code));
}

char* gen_field(FieldNode node) {
        char* type_str = node.type_name;
        char* ident = node.ident;
        return stkt_format("       %s %s;", STKT_STR(type_str), STKT_STR(ident));
}

char* gen_enum(EnumNode node) {
        char* ident = node.ident;
        char* variants = node.variants;
        return stkt_format("typedef enum {\n%s} %s;\nSTKT_SLICE_DEFINE(%s, stkt_slice_%s)\n#undef __stkt_new_%s\n#define __stkt_new_%s() ((%s)0)\n", STKT_STR(variants), STKT_STR(ident), STKT_STR(ident), STKT_STR(ident), STKT_STR(ident), STKT_STR(ident), STKT_STR(ident));
}

char* gen_enumaccess(EnumAccessNode node) {
        char* ident = node.ident;
        char* variant = node.variant;
        return stkt_format("%s_%s", STKT_STR(ident), STKT_STR(variant));
}

char* gen_type_head(char* ident) {
        return stkt_format("typedef struct %s %s;\nSTKT_SLICE_DEFINE(%s, stkt_slice_%s)\n", STKT_STR(ident), STKT_STR(ident), STKT_STR(ident), STKT_STR(ident));
}

char* gen_typedecl(TypeDeclNode node) {
        char* ident = node.ident;
        char* fields = node.fields;
        char* inits = node.inits;
        char* body = STKT_ADD(STKT_ADD(STKT_ADD(stkt_format("struct %s ", STKT_STR(ident)), "{\n"), fields), "};\n");
        return STKT_ADD(STKT_ADD(STKT_ADD(STKT_ADD(body, stkt_format("#undef __stkt_new_%s\n#define __stkt_new_%s() ", STKT_STR(ident), STKT_STR(ident))), stkt_format("({ %s __v; ", STKT_STR(ident))), inits), "__v; })");
}

char* gen_scan(ScanNode node) {
        if ((bool)STKT_EQ(node.type_name, "str")) {
        return "stkt_scan_str()";
    }
        if ((bool)((bool)((bool)STKT_EQ(node.type_name, "i32") || (bool)STKT_EQ(node.type_name, "i16")) || (bool)STKT_EQ(node.type_name, "i8"))) {
        return "stkt_scan_i32()";
    }
        if ((bool)((bool)((bool)STKT_EQ(node.type_name, "f32") || (bool)STKT_EQ(node.type_name, "f64")) || (bool)STKT_EQ(node.type_name, "float"))) {
        return "stkt_scan_f64()";
    }
        if ((bool)((bool)((bool)((bool)STKT_EQ(node.type_name, "u8") || (bool)STKT_EQ(node.type_name, "u16")) || (bool)STKT_EQ(node.type_name, "u32")) || (bool)STKT_EQ(node.type_name, "u64"))) {
        return "stkt_scan_u64()";
    }
        if ((bool)STKT_EQ(node.type_name, "bool")) {
        return "stkt_scan_bool()";
    }
        if ((bool)STKT_EQ(node.type_name, "char")) {
        return "stkt_scan_char()";
    }
        return "stkt_scan_i32()";
}

char* to_slice_c_type(char* elem_t) {
        if ((bool)STKT_EQ(elem_t, "int")) {
        return "stkt_slice_i32";
    }
        if ((bool)STKT_EQ(elem_t, "float")) {
        return "stkt_slice_f32";
    }
        return stkt_format("stkt_slice_%s", STKT_STR(elem_t));
}

char* gen_slice_decl(SliceDeclNode node) {
        char* name = node.name;
        return stkt_format("    %s %s;\n    STKT_SLICE_INIT(%s);\n%s", STKT_STR(node.elem_type), STKT_STR(name), STKT_STR(name), STKT_STR(node.elements));
}

char* gen_append(AppendNode node) {
        char* arr = node.arr;
        char* val = node.val;
        return stkt_format("    STKT_SLICE_APPEND(%s, (%s));", STKT_STR(arr), STKT_STR(val));
}

char* gen_isok(IsOkNode node) {
        char* expr_val = node.expr;
        char* msg_val = node.msg;
        char* c_t = "__auto_type";
        if ((bool)(STKT_LEN(node.type_name) > 0)) {
        c_t = to_c_type(node.type_name);
    }
        return stkt_format("({ %s __v = %s; if (__stkt_has_error) { fprintf(stderr, \"[Error]: %%s\\n\", %s); exit(1); } __v; })", STKT_STR(c_t), STKT_STR(expr_val), STKT_STR(msg_val));
}

char* gen_or(OrNode node) {
        char* expr_val = node.expr;
        char* fallback_val = node.fallback;
        char* c_t = "__auto_type";
        if ((bool)(STKT_LEN(node.type_name) > 0)) {
        c_t = to_c_type(node.type_name);
    }
        return stkt_format("({ %s __v = %s; if (__stkt_has_error) { __stkt_clear_err(); __v = %s; } __v; })", STKT_STR(c_t), STKT_STR(expr_val), STKT_STR(fallback_val));
}

char* gen_headers() {
        return get_runtime_headers();
}

char* gen_runtime(RuntimeFeatures features) {
        char* rt = get_runtime_core();
        if (features.needs_error) {
        char* code_error = get_runtime_error();
        rt = stkt_format("%s%s\n", STKT_STR(rt), STKT_STR(code_error));
    }
        if (features.needs_slices) {
        char* code_slices = get_runtime_slices();
        rt = stkt_format("%s%s\n", STKT_STR(rt), STKT_STR(code_slices));
    }
        if (features.needs_strings) {
        char* code_strings = get_runtime_strings();
        rt = stkt_format("%s%s\n", STKT_STR(rt), STKT_STR(code_strings));
    }
        if (features.needs_hmap) {
        char* code_hmap = get_runtime_hmap();
        rt = stkt_format("%s%s\n", STKT_STR(rt), STKT_STR(code_hmap));
    }
        if (features.needs_io) {
        char* code_io = get_runtime_io();
        rt = stkt_format("%s%s\n", STKT_STR(rt), STKT_STR(code_io));
    }
        if (features.needs_os) {
        char* code_os = get_runtime_os();
        rt = stkt_format("%s%s\n", STKT_STR(rt), STKT_STR(code_os));
    }
        if (features.needs_time) {
        char* code_time = get_runtime_time();
        rt = stkt_format("%s%s\n", STKT_STR(rt), STKT_STR(code_time));
    }
        return rt;
}

char* gen_aliased_proc(ProcNode node, char* alias) {
        char* c_ret = to_c_type(node.ret_type);
        char* final_name = node.name;
        if ((bool)(STKT_LEN(alias) > 0)) {
        final_name = stkt_format("%s_%s", STKT_STR(alias), STKT_STR(node.name));
    }
        return stkt_format("%s %s(%s) {\n%s}\n", STKT_STR(c_ret), STKT_STR(final_name), STKT_STR(node.params), STKT_STR(node.body));
}

char* net_marker() {
        return "/* stkt: link with -lcurl */\n";
}

char* gen_program(char* procs, char* main_body, char* net_runtime) {
        char* header = gen_headers();
        char* full_src = stkt_format("%s\n%s", STKT_STR(procs), STKT_STR(main_body));
        if ((bool)(STKT_LEN(net_runtime) > 0)) {
        full_src = stkt_format("%s\n%s", STKT_STR(full_src), STKT_STR(net_runtime));
        char* marker = net_marker();
        header = stkt_format("%s%s", STKT_STR(marker), STKT_STR(header));
    }
        RuntimeFeatures features = detect_features(full_src);
        char* runtime = gen_runtime(features);
        char* main_wrapper = STKT_ADD(STKT_ADD("int main(int argc, char** argv) {\n    __stkt_argc = argc;\n    __stkt_argv = argv;\n", main_body), "    return 0;\n}\n");
        char* full = STKT_ADD(STKT_ADD(STKT_ADD(STKT_ADD(header, runtime), net_runtime), procs), main_wrapper);
        return full;
}


#undef STKT_FILE
#define STKT_FILE "compiler/main.stkt"
#undef STKT_FILE
#define STKT_FILE "src/stdlib/io.stkt"
bool file_exists(char* path) {
        return stkt_file_exists(path);
}

bool write_text(char* path, char* content) {
        return stkt_file_write(path, content);
}

char* read_text(char* path) {
        return stkt_file_read(path);
}

bool append_text(char* path, char* content) {
        return stkt_file_append(path, content);
}

int32_t file_size(char* path) {
        if (file_exists(path)) {
        return stkt_file_size(path);
    } else {
        return (-1);
    }
}


#undef STKT_FILE
#define STKT_FILE "compiler/main.stkt"
#undef STKT_FILE
#define STKT_FILE "src/stdlib/os.stkt"
int32_t arg_count() {
        return stkt_args_count();
}

stkt_slice_str get_args() {
        return stkt_get_args();
}

char* get_env(char* key) {
        return stkt_get_env(key);
}

char* exe_dir() {
        return stkt_exe_dir();
}

int32_t system_cmd(char* cmd) {
        return stkt_system(cmd);
}


#undef STKT_FILE
#define STKT_FILE "compiler/main.stkt"
#undef STKT_FILE
#define STKT_FILE "compiler/parse.stkt"
bool is_already_sync(stkt_slice_str synced, char* file) {
        int32_t n = STKT_LEN(synced);
        int32_t i = 0;
        while ((bool)(i < n)) {
        if ((bool)STKT_EQ(STKT_ITEM(synced, i, 20), file)) {
        return ((bool)1);
    }
        i = STKT_ADD(i, 1);
    }
        return ((bool)0);
}

char* stdlib_path(char* file) {
        char* local = STKT_ADD("src/stdlib/", file);
        if (file_exists(local)) {
        return local;
    }
        char* dir = exe_dir();
        char* repo = STKT_ADD(STKT_ADD(dir, "/../src/stdlib/"), file);
        if (file_exists(repo)) {
        return repo;
    }
        return STKT_ADD(STKT_ADD(dir, "/../share/stkt/stdlib/"), file);
}

char* read_module(char* path) {
        if (((bool)(!file_exists(path)))) {
        printf("%s\n", stkt_format("Stkt error: module not found: %s", STKT_STR(path)));
        stkt_exit(1);
    }
        return read_text(path);
}

char* clean_module_path(char* raw) {
        char* s = raw;
        if ((bool)((bool)(STKT_LEN(s) >= 2) && (bool)STKT_EQ(s[__stkt_at(0, STKT_COUNT(s), STKT_FILE, 53)], '"'))) {
        int32_t last_idx = STKT_LEN(s) - 1;
        s = stkt_str_slice(s, 1, last_idx);
    }
        if (((bool)(!stkt_str_contains(s, ".stkt")))) {
        if ((bool)((bool)((bool)((bool)((bool)((bool)((bool)((bool)((bool)((bool)((bool)((bool)((bool)((bool)((bool)STKT_EQ(s, "string") || (bool)STKT_EQ(s, "collections")) || (bool)STKT_EQ(s, "algo")) || (bool)STKT_EQ(s, "set")) || (bool)STKT_EQ(s, "time")) || (bool)STKT_EQ(s, "json")) || (bool)STKT_EQ(s, "queue")) || (bool)STKT_EQ(s, "stackt")) || (bool)STKT_EQ(s, "io")) || (bool)STKT_EQ(s, "os")) || (bool)STKT_EQ(s, "math")) || (bool)STKT_EQ(s, "memory")) || (bool)STKT_EQ(s, "arena")) || (bool)STKT_EQ(s, "http")) || (bool)STKT_EQ(s, "ws"))) {
        return stdlib_path(STKT_ADD(s, ".stkt"));
    }
        return stkt_format("%s.stkt", STKT_STR(s));
    }
        return s;
}

int32_t gen_mark(GenCtx g, int32_t pos) {
        return mark_at(g.marks, STKT_ADD(g.start, pos));
}

int32_t mark_at(stkt_slice_i32 marks, int32_t i) {
        return STKT_ITEM(marks, i, 72);
}

void stop_at(char* src, int32_t pos, char* msg) {
        char* shown = diag_format("", src, pos, "error", msg);
        printf("%s\n", STKT_STR(shown));
        stkt_exit(1);
}

int32_t expect_tok(char* src, int32_t start, TokenKind kind, char* what) {
        Token tok = next_token(src, start);
        if ((bool)!STKT_EQ(tok.kind, kind)) {
        char* found = token_name(tok);
        stop_at(src, tok.pos, stkt_format("expected %s, found %s", STKT_STR(what), STKT_STR(found)));
    }
        return tok.next_pos;
}

SyncNode parse_sync(char* src, int32_t start) {
        int32_t p = start;
        Token tok_sync = next_token(src, p);
        p = tok_sync.next_pos;
        Token tok_path = next_token(src, p);
        if ((bool)!STKT_EQ(tok_path.kind, TokenKind_TokStr)) {
        stop_at(src, tok_path.pos, "expected a module name in quotes");
    }
        p = tok_path.next_pos;
        char* clean_path = clean_module_path(tok_path.text);
        char* alias = "";
        Token tok_peek = next_token(src, p);
        if ((bool)((bool)STKT_EQ(tok_peek.kind, TokenKind_TokAs) || (bool)STKT_EQ(tok_peek.text, "as"))) {
        p = tok_peek.next_pos;
        Token tok_alias = next_token(src, p);
        alias = tok_alias.text;
        p = tok_alias.next_pos;
    }
        if ((bool)((bool)STKT_EQ(STKT_LEN(alias), 0) && ((bool)((bool)STKT_EQ(tok_path.text, "\"http\"") || (bool)STKT_EQ(tok_path.text, "\"ws\""))))) {
        char* quoted = tok_path.text;
        alias = stkt_str_slice(quoted, 1, (STKT_LEN(quoted) - 1));
    }
        return (SyncNode){clean_path, alias, p};
}

ParseResult parse_type(char* src, int32_t start) {
        Token tok = next_token(src, start);
        int32_t p = tok.next_pos;
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokLBracket)) {
        Token tok_elem = next_token(src, p);
        if ((bool)!STKT_EQ(tok_elem.kind, TokenKind_TokIdent)) {
        stop_at(src, tok_elem.pos, "lists of this type are not supported yet");
    }
        p = expect_tok(src, tok_elem.next_pos, TokenKind_TokRBracket, "']'");
        return (ParseResult){to_slice_c_type(tok_elem.text), p};
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokHMap)) {
        p = expect_tok(src, p, TokenKind_TokLBracket, "'['");
        Token tok_key = next_token(src, p);
        Token tok_sep = next_token(src, tok_key.next_pos);
        if ((bool)((bool)!STKT_EQ(tok_sep.kind, TokenKind_TokColon) && (bool)!STKT_EQ(tok_sep.kind, TokenKind_TokComma))) {
        char* sep_found = token_name(tok_sep);
        stop_at(src, tok_sep.pos, stkt_format("expected ':', found %s", STKT_STR(sep_found)));
    }
        Token tok_val = next_token(src, tok_sep.next_pos);
        p = expect_tok(src, tok_val.next_pos, TokenKind_TokRBracket, "']'");
        if ((bool)((bool)!STKT_EQ(tok_key.text, "str") || ((bool)((bool)((bool)!STKT_EQ(tok_val.text, "i32") && (bool)!STKT_EQ(tok_val.text, "int")) && (bool)!STKT_EQ(tok_val.text, "str"))))) {
        stop_at(src, tok.pos, "only hmap[str: i32] and hmap[str: str] are supported yet");
    }
        if ((bool)STKT_EQ(tok_val.text, "str")) {
        return (ParseResult){"__stkt_map_str_str*", p};
    }
        return (ParseResult){"__stkt_map_str_i32*", p};
    }
        if ((bool)!STKT_EQ(tok.kind, TokenKind_TokIdent)) {
        char* found = token_name(tok);
        stop_at(src, tok.pos, stkt_format("expected a type, found %s", STKT_STR(found)));
    }
        if ((bool)STKT_EQ(tok.text, "str")) {
        Token tok_cap = next_token(src, p);
        if ((bool)STKT_EQ(tok_cap.kind, TokenKind_TokLBracket)) {
        p = expect_tok(src, tok_cap.next_pos, TokenKind_TokInt, "a length");
        p = expect_tok(src, p, TokenKind_TokRBracket, "']'");
    }
    }
        return (ParseResult){to_c_type(tok.text), p};
}

ParseResult parse_params(char* src, int32_t start) {
        int32_t p = expect_tok(src, start, TokenKind_TokLParen, "'('");
        char* params = "";
        Token tok_first = next_token(src, p);
        if ((bool)STKT_EQ(tok_first.kind, TokenKind_TokRParen)) {
        return (ParseResult){"", tok_first.next_pos};
    }
        while (((bool)1)) {
        Token tok_name = next_token(src, p);
        p = expect_tok(src, p, TokenKind_TokIdent, "a parameter name");
        p = expect_tok(src, p, TokenKind_TokColon, "':'");
        ParseResult param_type = parse_type(src, p);
        p = param_type.next_pos;
        if ((bool)(STKT_LEN(params) > 0)) {
        params = STKT_ADD(params, ", ");
    }
        params = stkt_format("%s%s %s", STKT_STR(params), STKT_STR(param_type.text), STKT_STR(tok_name.text));
        Token tok_sep = next_token(src, p);
        if ((bool)!STKT_EQ(tok_sep.kind, TokenKind_TokComma)) {
        break;
    }
        p = tok_sep.next_pos;
    }
        p = expect_tok(src, p, TokenKind_TokRParen, "',' or ')'");
        return (ParseResult){params, p};
}

ParseResult parse_args(GenCtx g, int32_t start) {
        char* src = g.src;
        int32_t p = start;
        char* args = "";
        Token tok_first = next_token(src, p);
        if ((bool)STKT_EQ(tok_first.kind, TokenKind_TokRParen)) {
        return (ParseResult){"", tok_first.next_pos};
    }
        while (((bool)1)) {
        ParseResult arg = parse_ternary(g, p);
        p = arg.next_pos;
        if ((bool)(STKT_LEN(args) > 0)) {
        args = STKT_ADD(args, ", ");
    }
        args = STKT_ADD(args, arg.text);
        Token tok_sep = next_token(src, p);
        if ((bool)!STKT_EQ(tok_sep.kind, TokenKind_TokComma)) {
        break;
    }
        p = tok_sep.next_pos;
    }
        p = expect_tok(src, p, TokenKind_TokRParen, "',' or ')'");
        return (ParseResult){args, p};
}

ParseResult parse_interpolated_str(GenCtx g, int32_t start, char* s_val, int32_t next_p) {
        char* src = g.src;
        if (((bool)(!stkt_str_contains(s_val, "{")))) {
        return (ParseResult){s_val, next_p};
    }
        int32_t n = STKT_LEN(s_val);
        char* fmt_str = "";
        char* arg_str = "";
        bool has_arg = ((bool)0);
        int32_t i = 0;
        while ((bool)(i < n)) {
        bool is_var = ((bool)0);
        if ((bool)STKT_EQ(s_val[__stkt_at(i, STKT_COUNT(s_val), STKT_FILE, 234)], '{')) {
        int32_t j = STKT_ADD(i, 1);
        while ((bool)((bool)(j < n) && (bool)!STKT_EQ(s_val[__stkt_at(j, STKT_COUNT(s_val), STKT_FILE, 236)], '}'))) {
        j = STKT_ADD(j, 1);
    }
        if ((bool)((bool)(j < n) && is_valid_interp_var(stkt_str_slice(s_val, (STKT_ADD(i, 1)), j)))) {
        is_var = ((bool)1);
        ParseResult part = parse_ternary(g, STKT_ADD(STKT_ADD(start, i), 1));
        int32_t part_end = skip_whitespace(src, part.next_pos);
        if ((bool)!STKT_EQ(part_end, STKT_ADD(start, j))) {
        stop_at(src, part_end, "expected one expression between the braces");
    }
        fmt_str = STKT_ADD(fmt_str, "%s");
        if (has_arg) {
        arg_str = STKT_ADD(arg_str, ", ");
    }
        arg_str = stkt_format("%sSTKT_STR(%s)", STKT_STR(arg_str), STKT_STR(part.text));
        has_arg = ((bool)1);
        i = STKT_ADD(j, 1);
    }
    }
        if (((bool)(!is_var))) {
        if ((bool)STKT_EQ(s_val[__stkt_at(i, STKT_COUNT(s_val), STKT_FILE, 256)], '%')) {
        fmt_str = STKT_ADD(fmt_str, "%");
    }
        char* ch_str = stkt_str_slice(s_val, i, (STKT_ADD(i, 1)));
        fmt_str = STKT_ADD(fmt_str, ch_str);
        i = STKT_ADD(i, 1);
    }
    }
        if (((bool)(!has_arg))) {
        return (ParseResult){s_val, next_p};
    }
        InterpolatedStrNode node = (InterpolatedStrNode){fmt_str, arg_str, next_p};
        return (ParseResult){gen_interpolate(node), next_p};
}

ParseResult parse_lambda(char* src, int32_t start) {
        Token tok_l = next_token(src, start);
        int32_t p = expect_tok(src, tok_l.next_pos, TokenKind_TokColon, "':'");
        ParseResult ret_type = parse_type(src, p);
        ParseResult params = parse_params(src, ret_type.next_pos);
        p = expect_tok(src, params.next_pos, TokenKind_TokLBrace, "'{'");
        int32_t depth = 1;
        while ((bool)(depth > 0)) {
        Token tok = next_token(src, p);
        if ((bool)((bool)STKT_EQ(tok.kind, TokenKind_TokEof) || (bool)STKT_EQ(tok.kind, TokenKind_TokUnknown))) {
        char* found = token_name(tok);
        stop_at(src, tok.pos, stkt_format("expected '}', found %s", STKT_STR(found)));
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokLBrace)) {
        depth = STKT_ADD(depth, 1);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokRBrace)) {
        depth = depth - 1;
    }
        p = tok.next_pos;
    }
        int32_t lam_pos = tok_l.next_pos;
        return (ParseResult){stkt_format("__lambda_%s", STKT_STR(lam_pos)), p};
}

char* gen_method(int32_t mark, char* target, char* member, char* args) {
        char* all_args = target;
        if ((bool)(STKT_LEN(args) > 0)) {
        all_args = stkt_format("%s, %s", STKT_STR(target), STKT_STR(args));
    }
        if ((bool)STKT_EQ(mark, mark_map_i32())) {
        return stkt_format("__stkt_map_%s_str_i32(%s)", STKT_STR(member), STKT_STR(all_args));
    }
        if ((bool)STKT_EQ(mark, mark_map_str())) {
        return stkt_format("__stkt_map_%s_str_str(%s)", STKT_STR(member), STKT_STR(all_args));
    }
        if ((bool)STKT_EQ(mark, mark_text())) {
        return stkt_format("stkt_str_%s(%s)", STKT_STR(member), STKT_STR(all_args));
    }
        return stkt_format("%s(%s)", STKT_STR(member), STKT_STR(all_args));
}

ParseResult parse_postfix(GenCtx g, int32_t start, char* value) {
        char* src = g.src;
        int32_t p = start;
        char* text = value;
        while (((bool)1)) {
        Token tok = next_token(src, p);
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokLBracket)) {
        ParseResult idx = parse_ternary(g, tok.next_pos);
        Token tok_dot1 = next_token(src, idx.next_pos);
        if ((bool)STKT_EQ(tok_dot1.kind, TokenKind_TokDot)) {
        p = expect_tok(src, tok_dot1.next_pos, TokenKind_TokDot, "'..'");
        ParseResult range_end = parse_ternary(g, p);
        p = expect_tok(src, range_end.next_pos, TokenKind_TokRBracket, "']'");
        text = stkt_format("stkt_str_slice(%s, %s, %s)", STKT_STR(text), STKT_STR(idx.text), STKT_STR(range_end.text));
        continue;
    }
        p = expect_tok(src, idx.next_pos, TokenKind_TokRBracket, "']'");
        int32_t idx_line = diag_line(src, tok.pos);
        if ((bool)STKT_EQ(gen_mark(g, tok.pos), mark_list())) {
        text = stkt_format("STKT_ITEM(%s, %s, %s)", STKT_STR(text), STKT_STR(idx.text), STKT_STR(idx_line));
    } else {
        text = stkt_format("%s[__stkt_at(%s, STKT_COUNT(%s), STKT_FILE, %s)]", STKT_STR(text), STKT_STR(idx.text), STKT_STR(text), STKT_STR(idx_line));
    }
        continue;
    }
        if ((bool)!STKT_EQ(tok.kind, TokenKind_TokDot)) {
        break;
    }
        Token member = next_token(src, tok.next_pos);
        if ((bool)STKT_EQ(member.kind, TokenKind_TokDot)) {
        break;
    }
        Token after = next_token(src, member.next_pos);
        if ((bool)((bool)STKT_EQ(member.kind, TokenKind_TokIsok) || (bool)STKT_EQ(member.text, "or"))) {
        p = expect_tok(src, member.next_pos, TokenKind_TokLParen, "'('");
        ParseResult handler = parse_ternary(g, p);
        p = expect_tok(src, handler.next_pos, TokenKind_TokRParen, "')'");
        if ((bool)STKT_EQ(member.kind, TokenKind_TokIsok)) {
        IsOkNode isok_node = (IsOkNode){text, handler.text, "", 0};
        text = gen_isok(isok_node);
    } else {
        OrNode or_node = (OrNode){text, handler.text, "", 0};
        text = gen_or(or_node);
    }
        continue;
    }
        if (((bool)(!is_word(member.text)))) {
        char* found = token_name(member);
        stop_at(src, member.pos, stkt_format("expected a name after '.', found %s", STKT_STR(found)));
    }
        if ((bool)STKT_EQ(after.kind, TokenKind_TokLParen)) {
        ParseResult args = parse_args(g, after.next_pos);
        text = gen_method(gen_mark(g, member.pos), text, member.text, args.text);
        p = args.next_pos;
    } else {
        text = STKT_ADD(STKT_ADD(text, "."), member.text);
        p = member.next_pos;
    }
    }
        return (ParseResult){text, p};
}

ParseResult parse_scan(GenCtx g, int32_t start) {
        char* src = g.src;
        Token tok_scan = next_token(src, start);
        Token tok_open = next_token(src, tok_scan.next_pos);
        int32_t p = tok_open.next_pos;
        if ((bool)STKT_EQ(tok_open.kind, TokenKind_TokColon)) {
        Token tok_plain = next_token(src, p);
        ScanNode plain_node = (ScanNode){tok_plain.text, tok_plain.next_pos};
        return (ParseResult){gen_scan(plain_node), tok_plain.next_pos};
    }
        p = expect_tok(src, tok_scan.next_pos, TokenKind_TokLParen, "':' or '('");
        char* prompt = "";
        Token tok_type = next_token(src, p);
        if (((bool)(!is_primitive_type(tok_type.text)))) {
        ParseResult prompt_res = parse_ternary(g, p);
        prompt = prompt_res.text;
        p = expect_tok(src, prompt_res.next_pos, TokenKind_TokComma, "','");
        tok_type = next_token(src, p);
    }
        p = expect_tok(src, tok_type.next_pos, TokenKind_TokRParen, "')'");
        ScanNode node_scan = (ScanNode){tok_type.text, p};
        char* scan_code = gen_scan(node_scan);
        if ((bool)(STKT_LEN(prompt) > 0)) {
        scan_code = stkt_format("(printf(\"%%s\", %s), fflush(stdout), %s)", STKT_STR(prompt), STKT_STR(scan_code));
    }
        return (ParseResult){scan_code, p};
}

ParseResult parse_primary(GenCtx g, int32_t start) {
        char* src = g.src;
        Token tok = next_token(src, start);
        int32_t p = tok.next_pos;
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokPop)) {
        p = expect_tok(src, p, TokenKind_TokLParen, "'('");
        ParseResult popped = parse_ternary(g, p);
        p = expect_tok(src, popped.next_pos, TokenKind_TokRParen, "')'");
        int32_t pop_line = diag_line(src, tok.pos);
        return parse_postfix(g, p, stkt_format("STKT_SLICE_POP(%s, %s)", STKT_STR(popped.text), STKT_STR(pop_line)));
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokLen)) {
        p = expect_tok(src, p, TokenKind_TokLParen, "'('");
        ParseResult measured = parse_ternary(g, p);
        p = expect_tok(src, measured.next_pos, TokenKind_TokRParen, "')'");
        return parse_postfix(g, p, stkt_format("STKT_LEN(%s)", STKT_STR(measured.text)));
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokStr)) {
        ParseResult str_res = parse_interpolated_str(g, tok.pos, tok.text, p);
        return parse_postfix(g, str_res.next_pos, str_res.text);
    }
        if ((bool)((bool)((bool)STKT_EQ(tok.kind, TokenKind_TokInt) || (bool)STKT_EQ(tok.kind, TokenKind_TokFloat)) || (bool)STKT_EQ(tok.kind, TokenKind_TokChar))) {
        return (ParseResult){tok.text, p};
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokTrue)) {
        return (ParseResult){"((bool)1)", p};
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokFalse)) {
        return (ParseResult){"((bool)0)", p};
    }
        if ((bool)((bool)((bool)STKT_EQ(tok.kind, TokenKind_TokNot) || (bool)STKT_EQ(tok.kind, TokenKind_TokMinus)) || (bool)STKT_EQ(tok.kind, TokenKind_TokTilde))) {
        ParseResult u_operand = parse_primary(g, p);
        UnaryNode node_unary = (UnaryNode){u_operand.text, tok.text, u_operand.next_pos};
        return (ParseResult){gen_unary(node_unary), u_operand.next_pos};
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokLambda)) {
        return parse_lambda(src, start);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokLBracket)) {
        char* elems = "";
        Token tok_first_elem = next_token(src, p);
        if ((bool)STKT_EQ(tok_first_elem.kind, TokenKind_TokRBracket)) {
        return (ParseResult){STKT_ADD("{", "}"), tok_first_elem.next_pos};
    }
        while (((bool)1)) {
        ParseResult elem = parse_ternary(g, p);
        p = elem.next_pos;
        if ((bool)(STKT_LEN(elems) > 0)) {
        elems = STKT_ADD(elems, ", ");
    }
        elems = STKT_ADD(elems, elem.text);
        Token tok_elem_sep = next_token(src, p);
        if ((bool)!STKT_EQ(tok_elem_sep.kind, TokenKind_TokComma)) {
        break;
    }
        p = tok_elem_sep.next_pos;
    }
        p = expect_tok(src, p, TokenKind_TokRBracket, "',' or ']'");
        return (ParseResult){STKT_ADD(STKT_ADD("{", elems), "}"), p};
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokLParen)) {
        Token tok_inside = next_token(src, p);
        Token tok_after = next_token(src, tok_inside.next_pos);
        if ((bool)(is_primitive_type(tok_inside.text) && (bool)STKT_EQ(tok_after.kind, TokenKind_TokRParen))) {
        ParseResult cast_val = parse_primary(g, tok_after.next_pos);
        CastNode node_cast = (CastNode){tok_inside.text, cast_val.text, cast_val.next_pos};
        return (ParseResult){gen_cast(node_cast), cast_val.next_pos};
    }
        ParseResult grp = parse_ternary(g, p);
        p = expect_tok(src, grp.next_pos, TokenKind_TokRParen, "')'");
        return parse_postfix(g, p, stkt_format("(%s)", STKT_STR(grp.text)));
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokOnkey)) {
        return parse_scan(g, start);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokIdent)) {
        char* name = tok.text;
        char* text = name;
        Token tok_peek = next_token(src, p);
        if ((bool)STKT_EQ(tok_peek.kind, TokenKind_TokLParen)) {
        ParseResult call_args = parse_args(g, tok_peek.next_pos);
        p = call_args.next_pos;
        if ((bool)STKT_EQ(gen_mark(g, tok.pos), mark_struct())) {
        text = STKT_ADD(STKT_ADD(STKT_ADD(stkt_format("(%s)", STKT_STR(name)), "{"), call_args.text), "}");
    } else {
        text = stkt_format("%s(%s)", STKT_STR(name), STKT_STR(call_args.text));
    }
    }
        if ((bool)STKT_EQ(tok_peek.kind, TokenKind_TokDot)) {
        Token member = next_token(src, tok_peek.next_pos);
        int32_t mark = gen_mark(g, member.pos);
        if ((bool)((bool)STKT_EQ(mark, mark_module()) || (bool)STKT_EQ(mark, mark_c_math()))) {
        p = expect_tok(src, member.next_pos, TokenKind_TokLParen, "'('");
        ParseResult mod_args = parse_args(g, p);
        p = mod_args.next_pos;
        text = stkt_format("%s_%s(%s)", STKT_STR(name), STKT_STR(member.text), STKT_STR(mod_args.text));
        if ((bool)STKT_EQ(mark, mark_c_math())) {
        text = stkt_format("%s(%s)", STKT_STR(member.text), STKT_STR(mod_args.text));
    }
    }
        if ((bool)STKT_EQ(mark, mark_enum())) {
        p = member.next_pos;
        text = stkt_format("%s_%s", STKT_STR(name), STKT_STR(member.text));
    }
    }
        return parse_postfix(g, p, text);
    }
        char* found = token_name(tok);
        stop_at(src, tok.pos, stkt_format("expected a value, found %s", STKT_STR(found)));
        return (ParseResult){"", p};
}

ParseResult parse_term(GenCtx g, int32_t start) {
        char* src = g.src;
        ParseResult res = parse_primary(g, start);
        while (((bool)1)) {
        Token op_tok = next_token(src, res.next_pos);
        if ((bool)((bool)((bool)!STKT_EQ(op_tok.kind, TokenKind_TokStar) && (bool)!STKT_EQ(op_tok.kind, TokenKind_TokSlash)) && (bool)!STKT_EQ(op_tok.kind, TokenKind_TokPercent))) {
        return res;
    }
        ParseResult rhs = parse_primary(g, op_tok.next_pos);
        char* combined = stkt_format("%s %s %s", STKT_STR(res.text), STKT_STR(op_tok.text), STKT_STR(rhs.text));
        char* rhs_text = rhs.text;
        if ((bool)((bool)!STKT_EQ(op_tok.kind, TokenKind_TokStar) && ((bool)(!is_digit(rhs_text[__stkt_at(0, STKT_COUNT(rhs_text), STKT_FILE, 555)]))))) {
        int32_t div_line = diag_line(src, op_tok.pos);
        combined = stkt_format("STKT_DIV(%s, %s, %s, %s)", STKT_STR(res.text), STKT_STR(op_tok.text), STKT_STR(rhs.text), STKT_STR(div_line));
    }
        res = (ParseResult){combined, rhs.next_pos};
    }
        return res;
}

bool is_number_text(char* text) {
        int32_t n = STKT_LEN(text);
        int32_t i = 0;
        while ((bool)(i < n)) {
        char ch = text[__stkt_at(i, STKT_COUNT(text), STKT_FILE, 569)];
        if ((bool)((bool)((bool)(is_alpha(ch) || (bool)STKT_EQ(ch, '"')) || (bool)STKT_EQ(ch, '\'')) || (bool)STKT_EQ(ch, '['))) {
        return ((bool)0);
    }
        i = STKT_ADD(i, 1);
    }
        return ((bool)1);
}

ParseResult parse_additive(GenCtx g, int32_t start) {
        char* src = g.src;
        ParseResult res = parse_term(g, start);
        while (((bool)1)) {
        Token op_tok = next_token(src, res.next_pos);
        if ((bool)((bool)!STKT_EQ(op_tok.kind, TokenKind_TokPlus) && (bool)!STKT_EQ(op_tok.kind, TokenKind_TokMinus))) {
        return res;
    }
        ParseResult rhs = parse_term(g, op_tok.next_pos);
        char* combined = stkt_format("%s %s %s", STKT_STR(res.text), STKT_STR(op_tok.text), STKT_STR(rhs.text));
        if ((bool)((bool)STKT_EQ(op_tok.kind, TokenKind_TokPlus) && ((bool)(!((bool)(is_number_text(res.text) && is_number_text(rhs.text))))))) {
        combined = stkt_format("STKT_ADD(%s, %s)", STKT_STR(res.text), STKT_STR(rhs.text));
    }
        res = (ParseResult){combined, rhs.next_pos};
    }
        return res;
}

ParseResult parse_shift(GenCtx g, int32_t start) {
        char* src = g.src;
        ParseResult res = parse_additive(g, start);
        while (((bool)1)) {
        Token op_tok = next_token(src, res.next_pos);
        if ((bool)((bool)!STKT_EQ(op_tok.kind, TokenKind_TokShl) && (bool)!STKT_EQ(op_tok.kind, TokenKind_TokShr))) {
        return res;
    }
        ParseResult rhs = parse_additive(g, op_tok.next_pos);
        char* combined = stkt_format("(%s) %s (%s)", STKT_STR(res.text), STKT_STR(op_tok.text), STKT_STR(rhs.text));
        res = (ParseResult){combined, rhs.next_pos};
    }
        return res;
}

ParseResult parse_relational(GenCtx g, int32_t start) {
        char* src = g.src;
        ParseResult res = parse_shift(g, start);
        while (((bool)1)) {
        Token op_tok = next_token(src, res.next_pos);
        if ((bool)((bool)((bool)((bool)!STKT_EQ(op_tok.kind, TokenKind_TokGt) && (bool)!STKT_EQ(op_tok.kind, TokenKind_TokLt)) && (bool)!STKT_EQ(op_tok.kind, TokenKind_TokGe)) && (bool)!STKT_EQ(op_tok.kind, TokenKind_TokLe))) {
        return res;
    }
        ParseResult rhs = parse_shift(g, op_tok.next_pos);
        char* combined = stkt_format("(bool)(%s %s %s)", STKT_STR(res.text), STKT_STR(op_tok.text), STKT_STR(rhs.text));
        res = (ParseResult){combined, rhs.next_pos};
    }
        return res;
}

ParseResult parse_equality(GenCtx g, int32_t start) {
        char* src = g.src;
        ParseResult res = parse_relational(g, start);
        while (((bool)1)) {
        Token op_tok = next_token(src, res.next_pos);
        if ((bool)((bool)!STKT_EQ(op_tok.kind, TokenKind_TokEq) && (bool)!STKT_EQ(op_tok.kind, TokenKind_TokNe))) {
        return res;
    }
        ParseResult rhs = parse_relational(g, op_tok.next_pos);
        char* combined = stkt_format("(bool)STKT_EQ(%s, %s)", STKT_STR(res.text), STKT_STR(rhs.text));
        if ((bool)STKT_EQ(op_tok.kind, TokenKind_TokNe)) {
        combined = stkt_format("(bool)!STKT_EQ(%s, %s)", STKT_STR(res.text), STKT_STR(rhs.text));
    }
        res = (ParseResult){combined, rhs.next_pos};
    }
        return res;
}

ParseResult parse_bit_and(GenCtx g, int32_t start) {
        char* src = g.src;
        ParseResult res = parse_equality(g, start);
        while (((bool)1)) {
        Token op_tok = next_token(src, res.next_pos);
        if ((bool)!STKT_EQ(op_tok.kind, TokenKind_TokAmp)) {
        return res;
    }
        ParseResult rhs = parse_equality(g, op_tok.next_pos);
        char* combined = stkt_format("(%s) & (%s)", STKT_STR(res.text), STKT_STR(rhs.text));
        res = (ParseResult){combined, rhs.next_pos};
    }
        return res;
}

ParseResult parse_bit_xor(GenCtx g, int32_t start) {
        char* src = g.src;
        ParseResult res = parse_bit_and(g, start);
        while (((bool)1)) {
        Token op_tok = next_token(src, res.next_pos);
        if ((bool)!STKT_EQ(op_tok.kind, TokenKind_TokCaret)) {
        return res;
    }
        ParseResult rhs = parse_bit_and(g, op_tok.next_pos);
        char* combined = stkt_format("(%s) ^ (%s)", STKT_STR(res.text), STKT_STR(rhs.text));
        res = (ParseResult){combined, rhs.next_pos};
    }
        return res;
}

ParseResult parse_bit_or(GenCtx g, int32_t start) {
        char* src = g.src;
        ParseResult res = parse_bit_xor(g, start);
        while (((bool)1)) {
        Token op_tok = next_token(src, res.next_pos);
        if ((bool)!STKT_EQ(op_tok.kind, TokenKind_TokPipe)) {
        return res;
    }
        ParseResult rhs = parse_bit_xor(g, op_tok.next_pos);
        char* combined = stkt_format("(%s) | (%s)", STKT_STR(res.text), STKT_STR(rhs.text));
        res = (ParseResult){combined, rhs.next_pos};
    }
        return res;
}

ParseResult parse_logical_and(GenCtx g, int32_t start) {
        char* src = g.src;
        ParseResult res = parse_bit_or(g, start);
        while (((bool)1)) {
        Token op_tok = next_token(src, res.next_pos);
        if ((bool)!STKT_EQ(op_tok.kind, TokenKind_TokAnd)) {
        return res;
    }
        ParseResult rhs = parse_bit_or(g, op_tok.next_pos);
        char* combined = stkt_format("(bool)(%s && %s)", STKT_STR(res.text), STKT_STR(rhs.text));
        res = (ParseResult){combined, rhs.next_pos};
    }
        return res;
}

ParseResult parse_expr(GenCtx g, int32_t start) {
        char* src = g.src;
        ParseResult res = parse_logical_and(g, start);
        while (((bool)1)) {
        Token op_tok = next_token(src, res.next_pos);
        if ((bool)!STKT_EQ(op_tok.kind, TokenKind_TokOr)) {
        return res;
    }
        ParseResult rhs = parse_logical_and(g, op_tok.next_pos);
        char* combined = stkt_format("(bool)(%s || %s)", STKT_STR(res.text), STKT_STR(rhs.text));
        res = (ParseResult){combined, rhs.next_pos};
    }
        return res;
}

ParseResult parse_ternary(GenCtx g, int32_t start) {
        char* src = g.src;
        ParseResult cond = parse_expr(g, start);
        Token tok_ternary = next_token(src, cond.next_pos);
        if ((bool)!STKT_EQ(tok_ternary.kind, TokenKind_TokQuestion)) {
        return cond;
    }
        ParseResult true_res = parse_ternary(g, tok_ternary.next_pos);
        int32_t p = expect_tok(src, true_res.next_pos, TokenKind_TokColon, "':'");
        ParseResult false_res = parse_ternary(g, p);
        TernaryNode n_ternary = (TernaryNode){cond.text, true_res.text, false_res.text, false_res.next_pos};
        return (ParseResult){gen_ternary(n_ternary), false_res.next_pos};
}

ParseResult parse_slice_elems(GenCtx g, int32_t start, char* name) {
        char* src = g.src;
        int32_t p = expect_tok(src, start, TokenKind_TokLBracket, "'['");
        char* code = "";
        Token tok_first = next_token(src, p);
        if ((bool)STKT_EQ(tok_first.kind, TokenKind_TokRBracket)) {
        return (ParseResult){"", tok_first.next_pos};
    }
        while (((bool)1)) {
        ParseResult elem = parse_ternary(g, p);
        p = elem.next_pos;
        code = stkt_format("%s    STKT_SLICE_APPEND(%s, (%s));\n", STKT_STR(code), STKT_STR(name), STKT_STR(elem.text));
        Token tok_sep = next_token(src, p);
        if ((bool)!STKT_EQ(tok_sep.kind, TokenKind_TokComma)) {
        break;
    }
        p = tok_sep.next_pos;
    }
        p = expect_tok(src, p, TokenKind_TokRBracket, "',' or ']'");
        return (ParseResult){code, p};
}

StmtResult parse_array_decl(GenCtx g, int32_t start) {
        char* src = g.src;
        Token tok_let = next_token(src, start);
        Token tok_name = next_token(src, tok_let.next_pos);
        int32_t p = expect_tok(src, tok_name.next_pos, TokenKind_TokLBracket, "'['");
        ParseResult size = parse_ternary(g, p);
        p = expect_tok(src, size.next_pos, TokenKind_TokRBracket, "']'");
        p = expect_tok(src, p, TokenKind_TokColon, "':'");
        ParseResult elem_type = parse_type(src, p);
        p = elem_type.next_pos;
        char* elems = "";
        Token tok_assign = next_token(src, p);
        if ((bool)STKT_EQ(tok_assign.kind, TokenKind_TokAssign)) {
        ParseResult init = parse_ternary(g, tok_assign.next_pos);
        elems = init.text;
        p = init.next_pos;
    }
        char* size_text = size.text;
        if (((bool)(!is_number_text(size_text)))) {
        int32_t size_line = diag_line(src, tok_name.pos);
        size_text = stkt_format("__stkt_size(%s, STKT_FILE, %s)", STKT_STR(size.text), STKT_STR(size_line));
    }
        ArrayDeclNode node = (ArrayDeclNode){tok_name.text, size_text, elem_type.text, elems, p};
        return (StmtResult){gen_array_decl(node), p};
}

StmtResult parse_let(GenCtx g, int32_t start) {
        char* src = g.src;
        Token tok_let = next_token(src, start);
        Token tok_name = next_token(src, tok_let.next_pos);
        char* name = tok_name.text;
        int32_t p = expect_tok(src, tok_let.next_pos, TokenKind_TokIdent, "a name");
        Token tok_next = next_token(src, p);
        if ((bool)STKT_EQ(tok_next.kind, TokenKind_TokLBracket)) {
        return parse_array_decl(g, start);
    }
        if ((bool)!STKT_EQ(tok_next.kind, TokenKind_TokColon)) {
        p = expect_tok(src, p, TokenKind_TokAssign, "':' or '='");
        ParseResult inferred = parse_ternary(g, p);
        bool is_int = ((bool)1);
        int32_t k = 0;
        char* inferred_text = inferred.text;
        while ((bool)(k < STKT_LEN(inferred_text))) {
        if (((bool)(!is_digit(inferred_text[__stkt_at(k, STKT_COUNT(inferred_text), STKT_FILE, 806)])))) {
        is_int = ((bool)0);
    }
        k = STKT_ADD(k, 1);
    }
        char* auto_type = "__auto_type";
        if (is_int) {
        auto_type = "int32_t";
    }
        LetNode auto_node = (LetNode){name, auto_type, inferred_text, inferred.next_pos};
        return (StmtResult){gen_let(auto_node), inferred.next_pos};
    }
        Token tok_type = next_token(src, tok_next.next_pos);
        Token tok_bracket = next_token(src, tok_type.next_pos);
        ParseResult c_type = parse_type(src, tok_next.next_pos);
        p = c_type.next_pos;
        Token tok_eq = next_token(src, p);
        bool has_value = (bool)STKT_EQ(tok_eq.kind, TokenKind_TokAssign);
        Token tok_value = tok_eq;
        if (has_value) {
        p = tok_eq.next_pos;
        tok_value = next_token(src, p);
    }
        if ((bool)((bool)STKT_EQ(tok_type.text, "str") && (bool)STKT_EQ(tok_bracket.kind, TokenKind_TokLBracket))) {
        Token tok_cap = next_token(src, tok_bracket.next_pos);
        if (((bool)(!has_value))) {
        return (StmtResult){STKT_ADD(STKT_ADD(stkt_format("    char %s[%s + 1] = ", STKT_STR(name), STKT_STR(tok_cap.text)), "{"), "0};"), p};
    }
        Token after_value = next_token(src, tok_value.next_pos);
        if ((bool)((bool)((bool)!STKT_EQ(tok_value.kind, TokenKind_TokStr) || (bool)STKT_EQ(after_value.kind, TokenKind_TokPlus)) || (bool)STKT_EQ(after_value.kind, TokenKind_TokDot))) {
        stop_at(src, tok_value.pos, "only a plain string can fill a str[N] yet");
    }
        return (StmtResult){stkt_format("    char %s[%s + 1] = %s;", STKT_STR(name), STKT_STR(tok_cap.text), STKT_STR(tok_value.text)), tok_value.next_pos};
    }
        if ((bool)((bool)STKT_EQ(tok_type.kind, TokenKind_TokLBracket) && ((bool)(((bool)(!has_value)) || (bool)STKT_EQ(tok_value.kind, TokenKind_TokLBracket))))) {
        char* elems_code = "";
        if (has_value) {
        ParseResult elems = parse_slice_elems(g, p, name);
        elems_code = elems.text;
        p = elems.next_pos;
    }
        SliceDeclNode n_slice = (SliceDeclNode){name, c_type.text, elems_code, p};
        return (StmtResult){gen_slice_decl(n_slice), p};
    }
        if ((bool)((bool)STKT_EQ(tok_type.kind, TokenKind_TokHMap) && ((bool)((bool)(((bool)(!has_value)) || (bool)STKT_EQ(tok_value.kind, TokenKind_TokLBrace)) || (bool)STKT_EQ(tok_value.kind, TokenKind_TokHMap))))) {
        if ((bool)(has_value && (bool)STKT_EQ(tok_value.kind, TokenKind_TokLBrace))) {
        p = expect_tok(src, tok_value.next_pos, TokenKind_TokRBrace, "'}' (a map starts empty)");
    }
        if ((bool)(has_value && (bool)STKT_EQ(tok_value.kind, TokenKind_TokHMap))) {
        p = expect_tok(src, tok_value.next_pos, TokenKind_TokLParen, "'('");
        p = expect_tok(src, p, TokenKind_TokRParen, "')'");
    }
        char* create = "__stkt_map_create_str_i32()";
        if ((bool)STKT_EQ(c_type.text, "__stkt_map_str_str*")) {
        create = "__stkt_map_create_str_str()";
    }
        LetNode map_node = (LetNode){name, c_type.text, create, p};
        return (StmtResult){gen_let(map_node), p};
    }
        char* value = "";
        if (has_value) {
        ParseResult value_res = parse_ternary(g, p);
        value = value_res.text;
        p = value_res.next_pos;
    }
        LetNode node = (LetNode){name, c_type.text, value, p};
        return (StmtResult){gen_let(node), p};
}

StmtResult parse_const(GenCtx g, int32_t start) {
        char* src = g.src;
        Token tok_const = next_token(src, start);
        Token tok_name = next_token(src, tok_const.next_pos);
        int32_t p = expect_tok(src, tok_const.next_pos, TokenKind_TokIdent, "a name");
        p = expect_tok(src, p, TokenKind_TokColon, "':'");
        ParseResult c_type = parse_type(src, p);
        p = expect_tok(src, c_type.next_pos, TokenKind_TokAssign, "'='");
        ParseResult value = parse_ternary(g, p);
        ConstNode node = (ConstNode){tok_name.text, c_type.text, value.text, value.next_pos};
        return (StmtResult){gen_const(node), value.next_pos};
}

StmtResult parse_append(GenCtx g, int32_t start) {
        char* src = g.src;
        Token tok_append = next_token(src, start);
        int32_t p = expect_tok(src, tok_append.next_pos, TokenKind_TokLParen, "'('");
        ParseResult list = parse_ternary(g, p);
        p = expect_tok(src, list.next_pos, TokenKind_TokComma, "','");
        ParseResult value = parse_ternary(g, p);
        p = expect_tok(src, value.next_pos, TokenKind_TokRParen, "')'");
        AppendNode node = (AppendNode){list.text, value.text, p};
        return (StmtResult){gen_append(node), p};
}

StmtResult parse_expr_stmt(GenCtx g, int32_t start) {
        char* src = g.src;
        ParseResult target = parse_ternary(g, start);
        Token tok_assign = next_token(src, target.next_pos);
        if ((bool)!STKT_EQ(tok_assign.kind, TokenKind_TokAssign)) {
        return (StmtResult){stkt_format("    %s;", STKT_STR(target.text)), target.next_pos};
    }
        ParseResult value = parse_ternary(g, tok_assign.next_pos);
        char* target_text = target.text;
        char* value_text = value.text;
        if ((bool)(stkt_str_contains(target_text, "STKT_ITEM(") && stkt_str_contains(value_text, "("))) {
        return (StmtResult){stkt_format("    ({ __auto_type __val = (%s); %s = __val; });", STKT_STR(value_text), STKT_STR(target_text)), value.next_pos};
    }
        AssignNode node = (AssignNode){target.text, value.text, value.next_pos};
        return (StmtResult){gen_assign(node), value.next_pos};
}

StmtResult parse_return(GenCtx g, int32_t start) {
        char* src = g.src;
        Token tok_ret = next_token(src, start);
        int32_t p = tok_ret.next_pos;
        Token tok_value = next_token(src, p);
        char* value = "";
        if (starts_value(tok_value.kind)) {
        ParseResult value_res = parse_ternary(g, p);
        value = value_res.text;
        p = value_res.next_pos;
    }
        ReturnNode node = (ReturnNode){value, p};
        return (StmtResult){gen_return(node), p};
}

TypeDeclNode parse_typedecl(char* src, int32_t start) {
        Token tok_type_kw = next_token(src, start);
        Token tok_ident = next_token(src, tok_type_kw.next_pos);
        int32_t p = expect_tok(src, tok_type_kw.next_pos, TokenKind_TokIdent, "a name");
        p = expect_tok(src, p, TokenKind_TokLBrace, "'{'");
        char* fields = "";
        char* inits = "";
        while (((bool)1)) {
        Token tok_field = next_token(src, p);
        if ((bool)STKT_EQ(tok_field.kind, TokenKind_TokRBrace)) {
        p = tok_field.next_pos;
        break;
    }
        if ((bool)(((bool)(!is_word(tok_field.text))) || (bool)STKT_EQ(tok_field.kind, TokenKind_TokUnknown))) {
        char* found = token_name(tok_field);
        stop_at(src, tok_field.pos, stkt_format("expected a field name or '}', found %s", STKT_STR(found)));
    }
        p = expect_tok(src, tok_field.next_pos, TokenKind_TokColon, "':'");
        ParseResult field_type = parse_type(src, p);
        p = field_type.next_pos;
        FieldNode field_node = (FieldNode){tok_field.text, field_type.text, p};
        char* field_code = gen_field(field_node);
        fields = stkt_format("%s%s\n", STKT_STR(fields), STKT_STR(field_code));
        char* first = gen_default(field_type.text);
        inits = stkt_format("%s__v.%s = %s; ", STKT_STR(inits), STKT_STR(tok_field.text), STKT_STR(first));
        Token tok_sep = next_token(src, p);
        if ((bool)STKT_EQ(tok_sep.kind, TokenKind_TokComma)) {
        p = tok_sep.next_pos;
    }
    }
        return (TypeDeclNode){tok_ident.text, fields, inits, p};
}

EnumNode parse_enum(char* src, int32_t start) {
        Token tok_enum_kw = next_token(src, start);
        Token tok_ident = next_token(src, tok_enum_kw.next_pos);
        char* enum_ident = tok_ident.text;
        int32_t p = expect_tok(src, tok_enum_kw.next_pos, TokenKind_TokIdent, "a name");
        p = expect_tok(src, p, TokenKind_TokLBrace, "'{'");
        char* variants = "";
        while (((bool)1)) {
        Token tok_variant = next_token(src, p);
        if ((bool)STKT_EQ(tok_variant.kind, TokenKind_TokRBrace)) {
        p = tok_variant.next_pos;
        break;
    }
        p = expect_tok(src, p, TokenKind_TokIdent, "a name or '}'");
        variants = stkt_format("%s    %s_%s,\n", STKT_STR(variants), STKT_STR(enum_ident), STKT_STR(tok_variant.text));
        Token tok_sep = next_token(src, p);
        if ((bool)STKT_EQ(tok_sep.kind, TokenKind_TokComma)) {
        p = tok_sep.next_pos;
    }
    }
        return (EnumNode){enum_ident, variants, p};
}

StmtResult parse_block(GenCtx g, int32_t start) {
        char* src = g.src;
        int32_t p = expect_tok(src, start, TokenKind_TokLBrace, "'{'");
        char* body = "";
        while (((bool)1)) {
        Token tok = next_token(src, p);
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokRBrace)) {
        p = tok.next_pos;
        break;
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokEof)) {
        stop_at(src, tok.pos, "expected '}', found the end of the file");
    }
        StmtResult stmt = parse_stmt(g, p);
        p = stmt.next_pos;
        body = stkt_format("%s    %s\n", STKT_STR(body), STKT_STR(stmt.code));
    }
        return (StmtResult){body, p};
}

StmtResult parse_if(GenCtx g, int32_t start) {
        char* src = g.src;
        Token tok_if = next_token(src, start);
        ParseResult cond = parse_expr(g, tok_if.next_pos);
        StmtResult then_block = parse_block(g, cond.next_pos);
        int32_t p = then_block.next_pos;
        char* else_body = "";
        Token tok_else = next_token(src, p);
        if ((bool)STKT_EQ(tok_else.kind, TokenKind_TokElse)) {
        Token tok_after = next_token(src, tok_else.next_pos);
        StmtResult else_part = then_block;
        if ((bool)STKT_EQ(tok_after.kind, TokenKind_TokIf)) {
        else_part = parse_if(g, tok_else.next_pos);
        else_body = stkt_format("    %s\n", STKT_STR(else_part.code));
    } else {
        else_part = parse_block(g, tok_else.next_pos);
        else_body = else_part.code;
    }
        p = else_part.next_pos;
    }
        IfNode node = (IfNode){cond.text, then_block.code, else_body, p};
        return (StmtResult){gen_if(node), p};
}

ParseResult parse_for_part(GenCtx g, int32_t start) {
        char* src = g.src;
        Token tok = next_token(src, start);
        StmtResult part = (StmtResult){"", start};
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokLet)) {
        part = parse_let(g, start);
    } else {
        part = parse_expr_stmt(g, start);
    }
        char* stmt_code = part.code;
        char* code = stkt_str_trim(stmt_code);
        return (ParseResult){stkt_str_slice(code, 0, STKT_LEN(code) - 1), part.next_pos};
}

StmtResult parse_for(GenCtx g, int32_t start) {
        char* src = g.src;
        Token tok_for = next_token(src, start);
        int32_t p = tok_for.next_pos;
        Token tok_first = next_token(src, p);
        Token tok_second = next_token(src, tok_first.next_pos);
        if ((bool)((bool)STKT_EQ(tok_first.kind, TokenKind_TokIdent) && (bool)STKT_EQ(tok_second.kind, TokenKind_TokIn))) {
        ParseResult coll = parse_expr(g, tok_second.next_pos);
        char* coll_text = coll.text;
        int32_t mark = gen_mark(g, tok_first.pos);
        if ((bool)!STKT_EQ(mark, 0)) {
        coll_text = gen_method(mark, coll_text, "keys", "");
    }
        StmtResult in_body = parse_block(g, coll.next_pos);
        ForinNode in_node = (ForinNode){tok_first.text, coll_text, in_body.code, in_body.next_pos};
        return (StmtResult){gen_for_in(in_node), in_body.next_pos};
    }
        bool has_paren = (bool)STKT_EQ(tok_first.kind, TokenKind_TokLParen);
        if (has_paren) {
        p = tok_first.next_pos;
    }
        ParseResult init = parse_for_part(g, p);
        p = expect_tok(src, init.next_pos, TokenKind_TokSemicolon, "';'");
        ParseResult cond = parse_expr(g, p);
        p = expect_tok(src, cond.next_pos, TokenKind_TokSemicolon, "';'");
        ParseResult iter = parse_for_part(g, p);
        p = iter.next_pos;
        if (has_paren) {
        p = expect_tok(src, p, TokenKind_TokRParen, "')'");
    }
        StmtResult body = parse_block(g, p);
        ForNode node = (ForNode){init.text, cond.text, iter.text, body.code, body.next_pos};
        return (StmtResult){gen_for(node), body.next_pos};
}

StmtResult parse_loop(GenCtx g, int32_t start) {
        char* src = g.src;
        Token tok_loop = next_token(src, start);
        ParseResult times = parse_expr(g, tok_loop.next_pos);
        int32_t p = times.next_pos;
        char* step_text = "1";
        Token tok_step = next_token(src, p);
        if ((bool)STKT_EQ(tok_step.kind, TokenKind_TokStep)) {
        ParseResult step_res = parse_expr(g, tok_step.next_pos);
        step_text = step_res.text;
        p = step_res.next_pos;
    }
        StmtResult body = parse_block(g, p);
        LoopNode node = (LoopNode){times.text, step_text, body.code, body.next_pos};
        return (StmtResult){gen_loop(node), body.next_pos};
}

StmtResult parse_match(GenCtx g, int32_t start) {
        char* src = g.src;
        Token tok_match = next_token(src, start);
        ParseResult cond = parse_expr(g, tok_match.next_pos);
        int32_t p = expect_tok(src, cond.next_pos, TokenKind_TokLBrace, "'{'");
        char* cases = "";
        while (((bool)1)) {
        Token tok_case = next_token(src, p);
        if ((bool)STKT_EQ(tok_case.kind, TokenKind_TokRBrace)) {
        p = tok_case.next_pos;
        break;
    }
        bool is_default = (bool)STKT_EQ(tok_case.kind, TokenKind_TokDefault);
        p = tok_case.next_pos;
        char* target = "";
        if (((bool)(!is_default))) {
        p = expect_tok(src, tok_case.pos, TokenKind_TokCase, "'case' or '}'");
        Token tok_target = next_token(src, p);
        if ((bool)((bool)STKT_EQ(tok_target.kind, TokenKind_TokDefault) || (bool)STKT_EQ(tok_target.text, "_"))) {
        is_default = ((bool)1);
        p = tok_target.next_pos;
    } else {
        ParseResult target_res = parse_expr(g, p);
        target = target_res.text;
        p = target_res.next_pos;
    }
    }
        StmtResult body = parse_block(g, p);
        p = body.next_pos;
        CaseNode case_node = (CaseNode){target, body.code, is_default, p};
        char* case_code = gen_case(case_node);
        cases = stkt_format("%s%s", STKT_STR(cases), STKT_STR(case_code));
    }
        MatchNode node = (MatchNode){cond.text, cases, p};
        return (StmtResult){gen_match(node), p};
}

StmtResult parse_stmt(GenCtx g, int32_t start) {
        char* src = g.src;
        Token tok = next_token(src, start);
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokLet)) {
        return parse_let(g, start);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokConst)) {
        return parse_const(g, start);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokAppend)) {
        return parse_append(g, start);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokOnscreen)) {
        ParseResult shown = parse_ternary(g, tok.next_pos);
        PrintNode n_print = (PrintNode){shown.text, "", shown.next_pos};
        return (StmtResult){gen_print(n_print), shown.next_pos};
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokReturn)) {
        return parse_return(g, start);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokBreak)) {
        BreakNode n_break = (BreakNode){tok.next_pos};
        return (StmtResult){gen_break(n_break), tok.next_pos};
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokContinue)) {
        ContinueNode n_continue = (ContinueNode){tok.next_pos};
        return (StmtResult){gen_continue(n_continue), tok.next_pos};
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokType)) {
        TypeDeclNode n_type = parse_typedecl(src, start);
        char* block_head = gen_type_head(n_type.ident);
        char* block_type = gen_typedecl(n_type);
        return (StmtResult){stkt_format("%s%s", STKT_STR(block_head), STKT_STR(block_type)), n_type.next};
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokEnum)) {
        EnumNode n_enum = parse_enum(src, start);
        return (StmtResult){gen_enum(n_enum), n_enum.next};
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokWhile)) {
        ParseResult while_cond = parse_expr(g, tok.next_pos);
        StmtResult while_body = parse_block(g, while_cond.next_pos);
        WhileNode n_while = (WhileNode){while_cond.text, while_body.code, while_body.next_pos};
        return (StmtResult){gen_while(n_while), while_body.next_pos};
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokIf)) {
        return parse_if(g, start);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokFor)) {
        return parse_for(g, start);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokLoop)) {
        return parse_loop(g, start);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokMatch)) {
        return parse_match(g, start);
    }
        if (((bool)(!starts_value(tok.kind)))) {
        char* found = token_name(tok);
        stop_at(src, tok.pos, stkt_format("expected a statement, found %s", STKT_STR(found)));
    }
        return parse_expr_stmt(g, start);
}

ProcNode parse_proc(GenCtx g, int32_t start) {
        char* src = g.src;
        Token tok_proc = next_token(src, start);
        Token tok_name = next_token(src, tok_proc.next_pos);
        int32_t p = expect_tok(src, tok_proc.next_pos, TokenKind_TokIdent, "a name");
        p = expect_tok(src, p, TokenKind_TokColon, "':' and the result type");
        ParseResult ret_type = parse_type(src, p);
        ParseResult params = parse_params(src, ret_type.next_pos);
        StmtResult body = parse_block(g, params.next_pos);
        return (ProcNode){tok_name.text, ret_type.text, params.text, body.code, body.next_pos};
}

char* extract_lambdas(GenCtx g) {
        char* src = g.src;
        int32_t p = 0;
        char* out = "";
        while (((bool)1)) {
        Token tok = next_token(src, p);
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokEof)) {
        break;
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokLambda)) {
        int32_t start = expect_tok(src, tok.next_pos, TokenKind_TokColon, "':'");
        ParseResult ret_type = parse_type(src, start);
        ParseResult params = parse_params(src, ret_type.next_pos);
        StmtResult body = parse_block(g, params.next_pos);
        int32_t lam_pos = tok.next_pos;
        char* l_id = stkt_format("%s", STKT_STR(lam_pos));
        LambdaNode node_lam = (LambdaNode){l_id, ret_type.text, params.text, body.code, body.next_pos};
        char* def_code = gen_lambda(node_lam);
        out = stkt_format("%s%s\n", STKT_STR(out), STKT_STR(def_code));
    }
        p = tok.next_pos;
    }
        return out;
}

char* gen_file_line(char* path) {
        return STKT_ADD(STKT_ADD("#undef STKT_FILE\n#define STKT_FILE \"", path), "\"\n");
}

ProgramParts parse_program_defs(GenCtx g, char* alias, stkt_slice_str synced_files, stkt_slice_str files, stkt_slice_i32 starts) {
        char* src = g.src;
        char* heads = "";
        int32_t p = 0;
        char* types = "";
        char* decls = "";
        char* procs = extract_lambdas(g);
        char* sub_procs = "";
        char* defines = "";
        char* undefs = "";
        while (((bool)1)) {
        Token tok = next_token(src, p);
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokEof)) {
        break;
    }
        if ((bool)((bool)STKT_EQ(tok.kind, TokenKind_TokExport) || (bool)STKT_EQ(tok.text, "export"))) {
        p = tok.next_pos;
        tok = next_token(src, p);
        if ((bool)((bool)((bool)!STKT_EQ(tok.kind, TokenKind_TokProc) && (bool)!STKT_EQ(tok.kind, TokenKind_TokType)) && (bool)!STKT_EQ(tok.kind, TokenKind_TokEnum))) {
        p = tok.next_pos;
        tok = next_token(src, p);
    }
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokType)) {
        TypeDeclNode n_type = parse_typedecl(src, p);
        p = n_type.next;
        char* type_c = gen_typedecl(n_type);
        types = stkt_format("%s%s\n", STKT_STR(types), STKT_STR(type_c));
        char* head_c = gen_type_head(n_type.ident);
        heads = stkt_format("%s%s", STKT_STR(heads), STKT_STR(head_c));
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokEnum)) {
        EnumNode n_enum = parse_enum(src, p);
        p = n_enum.next;
        char* enum_c = gen_enum(n_enum);
        heads = stkt_format("%s%s", STKT_STR(heads), STKT_STR(enum_c));
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokSync)) {
        SyncNode n_sync = parse_sync(src, p);
        p = n_sync.next;
        char* mod_file = n_sync.module_path;
        char* sync_key = stkt_format("%s:%s", STKT_STR(n_sync.alias), STKT_STR(mod_file));
        if (((bool)(!is_already_sync(synced_files, sync_key)))) {
        STKT_SLICE_APPEND(synced_files, (sync_key));
        char* mod_code = read_module(mod_file);
        if ((bool)(STKT_LEN(mod_code) > 0)) {
        ProgramParts sub = parse_program_defs(gen_file(mod_code, mod_file, files, starts, g.marks), n_sync.alias, synced_files, files, starts);
        heads = stkt_format("%s%s", STKT_STR(heads), STKT_STR(sub.heads));
        types = stkt_format("%s%s\n", STKT_STR(types), STKT_STR(sub.types));
        decls = stkt_format("%s%s\n", STKT_STR(decls), STKT_STR(sub.decls));
        sub_procs = stkt_format("%s%s\n", STKT_STR(sub_procs), STKT_STR(sub.procs));
    }
    }
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokProc)) {
        ProcNode n_proc = parse_proc(g, p);
        p = n_proc.next;
        char* c_ret = to_c_type(n_proc.ret_type);
        if ((bool)(STKT_LEN(alias) > 0)) {
        char* proc_c_alias = gen_aliased_proc(n_proc, alias);
        procs = stkt_format("%s%s\n", STKT_STR(procs), STKT_STR(proc_c_alias));
        defines = stkt_format("%s#define %s(...) %s_%s(__VA_ARGS__)\n", STKT_STR(defines), STKT_STR(n_proc.name), STKT_STR(alias), STKT_STR(n_proc.name));
        undefs = stkt_format("%s#undef %s\n", STKT_STR(undefs), STKT_STR(n_proc.name));
        decls = stkt_format("%s%s %s_%s(%s);\n", STKT_STR(decls), STKT_STR(c_ret), STKT_STR(alias), STKT_STR(n_proc.name), STKT_STR(n_proc.params));
    }
        if ((bool)STKT_EQ(STKT_LEN(alias), 0)) {
        char* proc_c_norm = gen_proc(n_proc);
        procs = stkt_format("%s%s\n", STKT_STR(procs), STKT_STR(proc_c_norm));
        decls = stkt_format("%s%s %s(%s);\n", STKT_STR(decls), STKT_STR(c_ret), STKT_STR(n_proc.name), STKT_STR(n_proc.params));
    }
    }
        if ((bool)((bool)((bool)((bool)!STKT_EQ(tok.kind, TokenKind_TokType) && (bool)!STKT_EQ(tok.kind, TokenKind_TokEnum)) && (bool)!STKT_EQ(tok.kind, TokenKind_TokProc)) && (bool)!STKT_EQ(tok.kind, TokenKind_TokSync))) {
        StmtResult stmt = parse_stmt(g, p);
        p = stmt.next_pos;
    }
    }
        char* file_line = gen_file_line(g.path);
        return (ProgramParts){heads, types, decls, stkt_format("%s%s%s%s%s", STKT_STR(sub_procs), STKT_STR(file_line), STKT_STR(defines), STKT_STR(procs), STKT_STR(undefs))};
}

GenCtx gen_file(char* src, char* path, stkt_slice_str files, stkt_slice_i32 starts, stkt_slice_i32 marks) {
        int32_t i = 0;
        while ((bool)((bool)(i < STKT_LEN(files) - 1) && (bool)!STKT_EQ(STKT_ITEM(files, i, 1354), path))) {
        i = STKT_ADD(i, 1);
    }
        return (GenCtx){src, path, STKT_ITEM(starts, i, 1357), marks};
}

char* parse_program(char* src, char* path, stkt_slice_str files, stkt_slice_i32 starts, stkt_slice_i32 marks) {
        GenCtx g = gen_file(src, path, files, starts, marks);
        char* heads = "";
        int32_t p = 0;
        char* file_line = gen_file_line(path);
        char* lambdas = extract_lambdas(g);
        char* procs_str = STKT_ADD(file_line, lambdas);
        char* decls_str = "";
        char* main_str = "";
        char* types_str = "";
        stkt_slice_str synced_files;
    STKT_SLICE_INIT(synced_files);

        while (((bool)1)) {
        Token tok = next_token(src, p);
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokEof)) {
        break;
    }
        if ((bool)((bool)STKT_EQ(tok.kind, TokenKind_TokExport) || (bool)STKT_EQ(tok.text, "export"))) {
        p = tok.next_pos;
        tok = next_token(src, p);
        if ((bool)((bool)((bool)!STKT_EQ(tok.kind, TokenKind_TokProc) && (bool)!STKT_EQ(tok.kind, TokenKind_TokType)) && (bool)!STKT_EQ(tok.kind, TokenKind_TokEnum))) {
        p = tok.next_pos;
        tok = next_token(src, p);
    }
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokProc)) {
        ProcNode n_proc = parse_proc(g, p);
        p = n_proc.next;
        char* proc_c = gen_proc(n_proc);
        procs_str = stkt_format("%s%s\n", STKT_STR(procs_str), STKT_STR(proc_c));
        char* c_ret = to_c_type(n_proc.ret_type);
        decls_str = stkt_format("%s%s %s(%s);\n", STKT_STR(decls_str), STKT_STR(c_ret), STKT_STR(n_proc.name), STKT_STR(n_proc.params));
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokType)) {
        TypeDeclNode n_type = parse_typedecl(src, p);
        p = n_type.next;
        char* type_c = gen_typedecl(n_type);
        types_str = stkt_format("%s%s\n", STKT_STR(types_str), STKT_STR(type_c));
        char* head_c = gen_type_head(n_type.ident);
        heads = stkt_format("%s%s", STKT_STR(heads), STKT_STR(head_c));
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokEnum)) {
        EnumNode n_enum = parse_enum(src, p);
        p = n_enum.next;
        char* enum_c = gen_enum(n_enum);
        heads = stkt_format("%s%s", STKT_STR(heads), STKT_STR(enum_c));
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokSync)) {
        SyncNode n_sync = parse_sync(src, p);
        p = n_sync.next;
        char* mod_file = n_sync.module_path;
        char* sync_key = stkt_format("%s:%s", STKT_STR(n_sync.alias), STKT_STR(mod_file));
        if (((bool)(!is_already_sync(synced_files, sync_key)))) {
        STKT_SLICE_APPEND(synced_files, (sync_key));
        char* mod_code = read_module(mod_file);
        if ((bool)(STKT_LEN(mod_code) > 0)) {
        ProgramParts sub = parse_program_defs(gen_file(mod_code, mod_file, files, starts, g.marks), n_sync.alias, synced_files, files, starts);
        heads = stkt_format("%s%s", STKT_STR(heads), STKT_STR(sub.heads));
        types_str = stkt_format("%s%s\n", STKT_STR(types_str), STKT_STR(sub.types));
        decls_str = stkt_format("%s%s\n", STKT_STR(decls_str), STKT_STR(sub.decls));
        procs_str = stkt_format("%s%s\n%s", STKT_STR(procs_str), STKT_STR(sub.procs), STKT_STR(file_line));
    }
    }
    }
        if ((bool)((bool)((bool)((bool)!STKT_EQ(tok.kind, TokenKind_TokProc) && (bool)!STKT_EQ(tok.kind, TokenKind_TokType)) && (bool)!STKT_EQ(tok.kind, TokenKind_TokEnum)) && (bool)!STKT_EQ(tok.kind, TokenKind_TokSync))) {
        StmtResult stmt = parse_stmt(g, p);
        p = stmt.next_pos;
        main_str = stkt_format("%s%s\n", STKT_STR(main_str), STKT_STR(stmt.code));
    }
    }
        char* full_defs = stkt_format("%s%s\n%s\n%s", STKT_STR(heads), STKT_STR(types_str), STKT_STR(decls_str), STKT_STR(procs_str));
        char* net_runtime = "";
        int32_t k = 0;
        while ((bool)(k < STKT_LEN(synced_files))) {
        char* synced = STKT_ITEM(synced_files, k, 1435);
        if ((bool)(stkt_str_contains(synced, stdlib_path("http.stkt")) || stkt_str_contains(synced, stdlib_path("ws.stkt")))) {
        net_runtime = read_module(stdlib_path("net_runtime.h"));
    }
        k = STKT_ADD(k, 1);
    }
        return gen_program(full_defs, main_str, net_runtime);
}


#undef STKT_FILE
#define STKT_FILE "compiler/main.stkt"
#undef STKT_FILE
#define STKT_FILE "compiler/tree.stkt"
int32_t tree_get(stkt_slice_i32 xs, int32_t i) {
        return STKT_ITEM(xs, i, 93);
}

void tree_set(stkt_slice_i32 xs, int32_t i, int32_t v) {
        STKT_ITEM(xs, i, 97) = v;
}

char* tree_str(stkt_slice_str xs, int32_t i) {
        return STKT_ITEM(xs, i, 101);
}

void tree_push(stkt_slice_i32 xs, int32_t v) {
        STKT_SLICE_APPEND(xs, (v));
}

void tree_push_str(stkt_slice_str xs, char* v) {
        STKT_SLICE_APPEND(xs, (v));
}

int32_t tree_size(stkt_slice_i32 xs) {
        return STKT_LEN(xs);
}

int32_t tree_count(stkt_slice_str xs) {
        return STKT_LEN(xs);
}

void tree_cut(stkt_slice_i32 xs, int32_t n) {
        while ((bool)(STKT_LEN(xs) > n)) {
        int32_t dropped = STKT_SLICE_POP(xs, 123);
    }
}

void tree_cut_str(stkt_slice_str xs, int32_t n) {
        while ((bool)(STKT_LEN(xs) > n)) {
        char* dropped_str = STKT_SLICE_POP(xs, 129);
    }
}

int32_t state_pos() {
        return 0;
}

int32_t state_failed() {
        return 1;
}

int32_t state_loops() {
        return 2;
}

int32_t state_floor() {
        return 3;
}

int32_t state_block() {
        return 4;
}

int32_t state_file() {
        return 5;
}

int32_t state_stop() {
        return 6;
}

int32_t state_depth() {
        return 7;
}

int32_t tree_new(CheckCtx cx, char* kind, int32_t pos, char* text) {
        int32_t id = tree_count(cx.texts) / 2;
        tree_push(cx.nodes, 0);
        tree_push(cx.nodes, 0);
        tree_push(cx.nodes, 0);
        tree_push(cx.nodes, 0);
        tree_push(cx.nodes, pos);
        tree_push_str(cx.texts, kind);
        tree_push_str(cx.texts, text);
        return id;
}

char* tree_kind(CheckCtx cx, int32_t id) {
        return tree_str(cx.texts, id * 2);
}

char* tree_text(CheckCtx cx, int32_t id) {
        return tree_str(cx.texts, STKT_ADD(id * 2, 1));
}

int32_t tree_a(CheckCtx cx, int32_t id) {
        return tree_get(cx.nodes, id * 5);
}

int32_t tree_b(CheckCtx cx, int32_t id) {
        return tree_get(cx.nodes, STKT_ADD(id * 5, 1));
}

int32_t tree_c(CheckCtx cx, int32_t id) {
        return tree_get(cx.nodes, STKT_ADD(id * 5, 2));
}

int32_t tree_next(CheckCtx cx, int32_t id) {
        return tree_get(cx.nodes, STKT_ADD(id * 5, 3));
}

int32_t tree_pos(CheckCtx cx, int32_t id) {
        return tree_get(cx.nodes, STKT_ADD(id * 5, 4));
}

void tree_set_next(CheckCtx cx, int32_t id, int32_t next) {
        tree_set(cx.nodes, STKT_ADD(id * 5, 3), next);
}

void tree_set_text(CheckCtx cx, int32_t id, char* text) {
        int32_t texts_at = STKT_ADD(id * 2, 1);
        tree_set_str(cx.texts, texts_at, text);
}

void tree_set_str(stkt_slice_str xs, int32_t i, char* v) {
        STKT_ITEM(xs, i, 196) = v;
}

int32_t tree_link(CheckCtx cx, int32_t id, int32_t a, int32_t b, int32_t c) {
        tree_set(cx.nodes, id * 5, a);
        tree_set(cx.nodes, STKT_ADD(id * 5, 1), b);
        tree_set(cx.nodes, STKT_ADD(id * 5, 2), c);
        return id;
}

int32_t tree_start(CheckCtx cx, int32_t id) {
        char* kind = tree_kind(cx, id);
        if ((bool)((bool)((bool)((bool)((bool)((bool)((bool)((bool)((bool)((bool)STKT_EQ(kind, "binary") || (bool)STKT_EQ(kind, "member")) || (bool)STKT_EQ(kind, "method")) || (bool)STKT_EQ(kind, "index")) || (bool)STKT_EQ(kind, "range")) || (bool)STKT_EQ(kind, "isok")) || (bool)STKT_EQ(kind, "or")) || (bool)STKT_EQ(kind, "ternary")) || (bool)STKT_EQ(kind, "assign")) || (bool)STKT_EQ(kind, "expr"))) {
        return tree_start(cx, tree_a(cx, id));
    }
        return tree_pos(cx, id);
}


#undef STKT_FILE
#define STKT_FILE "compiler/main.stkt"
#undef STKT_FILE
#define STKT_FILE "compiler/build_tree.stkt"
Token build_peek(CheckCtx cx) {
        return next_token(cx.src, tree_get(cx.state, state_pos()));
}

void build_goto(CheckCtx cx, int32_t pos) {
        if ((bool)STKT_EQ(tree_get(cx.state, state_failed()), 0)) {
        tree_set(cx.state, state_pos(), pos);
    }
}

void build_fail(CheckCtx cx, int32_t pos, char* msg) {
        if ((bool)STKT_EQ(tree_get(cx.state, state_failed()), 0)) {
        tree_push_str(cx.errs, diag_format(cx.path, cx.src, pos, "syntax error", msg));
        build_goto(cx, STKT_LEN(cx.src));
        tree_set(cx.state, state_failed(), 1);
        tree_set(cx.state, state_stop(), 1);
    }
}

void build_unexpected(CheckCtx cx, Token tok, char* what) {
        char* found = token_name(tok);
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokUnknown)) {
        build_fail(cx, tok.pos, STKT_ADD("unexpected ", found));
    } else {
        build_fail(cx, tok.pos, stkt_format("expected %s, found %s", STKT_STR(what), STKT_STR(found)));
    }
}

Token build_expect(CheckCtx cx, TokenKind kind, char* what) {
        Token tok = build_peek(cx);
        if ((bool)!STKT_EQ(tok.kind, kind)) {
        build_unexpected(cx, tok, what);
    } else {
        build_goto(cx, tok.next_pos);
    }
        return tok;
}

bool build_accept(CheckCtx cx, TokenKind kind) {
        Token tok = build_peek(cx);
        if ((bool)!STKT_EQ(tok.kind, kind)) {
        return ((bool)0);
    }
        build_goto(cx, tok.next_pos);
        return ((bool)1);
}

char* build_type_name(char* name) {
        if ((bool)STKT_EQ(name, "int")) {
        return "i32";
    }
        if ((bool)STKT_EQ(name, "float")) {
        return "f32";
    }
        return name;
}

char* build_type_text(CheckCtx cx) {
        Token tok = build_peek(cx);
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokLBracket)) {
        build_goto(cx, tok.next_pos);
        char* elem = build_type_text(cx);
        build_expect(cx, TokenKind_TokRBracket, "']'");
        return STKT_ADD(STKT_ADD("[", elem), "]");
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokHMap)) {
        build_goto(cx, tok.next_pos);
        build_expect(cx, TokenKind_TokLBracket, "'['");
        char* key = build_type_text(cx);
        if (((bool)(!build_accept(cx, TokenKind_TokComma)))) {
        build_expect(cx, TokenKind_TokColon, "':'");
    }
        char* val = build_type_text(cx);
        build_expect(cx, TokenKind_TokRBracket, "']'");
        return STKT_ADD(STKT_ADD(STKT_ADD(STKT_ADD("hmap[", key), ": "), val), "]");
    }
        build_expect(cx, TokenKind_TokIdent, "a type");
        if ((bool)((bool)STKT_EQ(tok.text, "str") && build_accept(cx, TokenKind_TokLBracket))) {
        Token size = build_expect(cx, TokenKind_TokInt, "a length");
        build_expect(cx, TokenKind_TokRBracket, "']'");
        return STKT_ADD(STKT_ADD("str[", size.text), "]");
    }
        return build_type_name(tok.text);
}

int32_t build_type(CheckCtx cx) {
        Token tok = build_peek(cx);
        char* text = build_type_text(cx);
        return tree_new(cx, "type", tok.pos, text);
}

int32_t build_params(CheckCtx cx) {
        build_expect(cx, TokenKind_TokLParen, "'('");
        if (build_accept(cx, TokenKind_TokRParen)) {
        return 0;
    }
        int32_t first = 0;
        int32_t last = 0;
        bool more = ((bool)1);
        while (more) {
        Token name = build_expect(cx, TokenKind_TokIdent, "a parameter name");
        build_expect(cx, TokenKind_TokColon, "':'");
        int32_t param_type = build_type(cx);
        int32_t param = tree_link(cx, tree_new(cx, "param", name.pos, name.text), param_type, 0, 0);
        if ((bool)STKT_EQ(first, 0)) {
        first = param;
    } else {
        tree_set_next(cx, last, param);
    }
        last = param;
        more = build_accept(cx, TokenKind_TokComma);
    }
        build_expect(cx, TokenKind_TokRParen, "',' or ')'");
        return first;
}

int32_t build_values(CheckCtx cx, TokenKind close, char* what) {
        if (build_accept(cx, close)) {
        return 0;
    }
        int32_t first = 0;
        int32_t last = 0;
        bool more = ((bool)1);
        while (more) {
        int32_t value = build_value(cx);
        if ((bool)STKT_EQ(first, 0)) {
        first = value;
    } else {
        tree_set_next(cx, last, value);
    }
        last = value;
        more = build_accept(cx, TokenKind_TokComma);
    }
        build_expect(cx, close, STKT_ADD("',' or ", what));
        return first;
}

int32_t build_string(CheckCtx cx, Token tok) {
        char* code = cx.src;
        int32_t first = 0;
        int32_t last = 0;
        int32_t i = STKT_ADD(tok.pos, 1);
        while ((bool)(i < tok.next_pos - 1)) {
        int32_t next_i = STKT_ADD(i, 1);
        if ((bool)STKT_EQ(code[__stkt_at(i, STKT_COUNT(code), STKT_FILE, 163)], '{')) {
        int32_t j = STKT_ADD(i, 1);
        while ((bool)((bool)(j < tok.next_pos) && (bool)!STKT_EQ(code[__stkt_at(j, STKT_COUNT(code), STKT_FILE, 165)], '}'))) {
        j = STKT_ADD(j, 1);
    }
        if ((bool)((bool)(j < tok.next_pos) && is_valid_interp_var(stkt_str_slice(code, (STKT_ADD(i, 1)), j)))) {
        build_goto(cx, STKT_ADD(i, 1));
        int32_t part = build_value(cx);
        int32_t part_end = skip_whitespace(code, tree_get(cx.state, state_pos()));
        if ((bool)!STKT_EQ(part_end, j)) {
        build_fail(cx, part_end, "expected one expression between the braces");
        return part;
    }
        if ((bool)STKT_EQ(first, 0)) {
        first = part;
    } else {
        tree_set_next(cx, last, part);
    }
        last = part;
        next_i = STKT_ADD(j, 1);
    }
    }
        i = next_i;
    }
        build_goto(cx, tok.next_pos);
        if ((bool)STKT_EQ(first, 0)) {
        return tree_new(cx, "str", tok.pos, tok.text);
    }
        return tree_link(cx, tree_new(cx, "interp", tok.pos, tok.text), first, 0, 0);
}

int32_t build_postfix(CheckCtx cx, int32_t start) {
        int32_t value = start;
        while (((bool)1)) {
        Token tok = build_peek(cx);
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokLBracket)) {
        build_goto(cx, tok.next_pos);
        int32_t index = build_value(cx);
        if (build_accept(cx, TokenKind_TokDot)) {
        build_expect(cx, TokenKind_TokDot, "'..'");
        int32_t range_end = build_value(cx);
        value = tree_link(cx, tree_new(cx, "range", tok.pos, ""), value, index, range_end);
    } else {
        value = tree_link(cx, tree_new(cx, "index", tok.pos, ""), value, index, 0);
    }
        build_expect(cx, TokenKind_TokRBracket, "']'");
        continue;
    }
        if ((bool)!STKT_EQ(tok.kind, TokenKind_TokDot)) {
        return value;
    }
        Token member = next_token(cx.src, tok.next_pos);
        if ((bool)STKT_EQ(member.kind, TokenKind_TokDot)) {
        return value;
    }
        if ((bool)((bool)STKT_EQ(member.kind, TokenKind_TokIsok) || (bool)STKT_EQ(member.text, "or"))) {
        build_goto(cx, member.next_pos);
        build_expect(cx, TokenKind_TokLParen, "'('");
        int32_t handler = build_value(cx);
        build_expect(cx, TokenKind_TokRParen, "')'");
        if ((bool)STKT_EQ(member.kind, TokenKind_TokIsok)) {
        value = tree_link(cx, tree_new(cx, "isok", member.pos, ""), value, handler, 0);
    } else {
        value = tree_link(cx, tree_new(cx, "or", member.pos, ""), value, handler, 0);
    }
        continue;
    }
        if ((bool)(((bool)(!is_word(member.text))) || (bool)STKT_EQ(member.kind, TokenKind_TokUnknown))) {
        build_unexpected(cx, member, "a name after '.'");
        return value;
    }
        build_goto(cx, member.next_pos);
        if (build_accept(cx, TokenKind_TokLParen)) {
        int32_t args = build_values(cx, TokenKind_TokRParen, "')'");
        value = tree_link(cx, tree_new(cx, "method", member.pos, member.text), value, args, 0);
    } else {
        value = tree_link(cx, tree_new(cx, "member", member.pos, member.text), value, 0, 0);
    }
    }
        return value;
}

int32_t build_scan(CheckCtx cx, int32_t pos) {
        int32_t node = tree_new(cx, "scan", pos, "");
        if (build_accept(cx, TokenKind_TokColon)) {
        return tree_link(cx, node, build_type(cx), 0, 0);
    }
        build_expect(cx, TokenKind_TokLParen, "':' or '('");
        int32_t prompt = 0;
        Token tok = build_peek(cx);
        if (((bool)(!is_primitive_type(tok.text)))) {
        prompt = build_value(cx);
        build_expect(cx, TokenKind_TokComma, "','");
    }
        int32_t wanted = build_type(cx);
        build_expect(cx, TokenKind_TokRParen, "')'");
        return tree_link(cx, node, wanted, prompt, 0);
}

int32_t build_primary(CheckCtx cx) {
        Token tok = build_peek(cx);
        if ((bool)((bool)STKT_EQ(tok.kind, TokenKind_TokEof) || ((bool)(!starts_value(tok.kind))))) {
        build_unexpected(cx, tok, "a value");
        return tree_new(cx, "name", tok.pos, "");
    }
        build_goto(cx, tok.next_pos);
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokInt)) {
        return tree_new(cx, "int", tok.pos, tok.text);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokFloat)) {
        return tree_new(cx, "float", tok.pos, tok.text);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokChar)) {
        return tree_new(cx, "char", tok.pos, tok.text);
    }
        if ((bool)((bool)STKT_EQ(tok.kind, TokenKind_TokTrue) || (bool)STKT_EQ(tok.kind, TokenKind_TokFalse))) {
        return tree_new(cx, "bool", tok.pos, tok.text);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokStr)) {
        return build_postfix(cx, build_string(cx, tok));
    }
        if ((bool)((bool)STKT_EQ(tok.kind, TokenKind_TokPop) || (bool)STKT_EQ(tok.kind, TokenKind_TokLen))) {
        build_expect(cx, TokenKind_TokLParen, "'('");
        int32_t operand = build_value(cx);
        build_expect(cx, TokenKind_TokRParen, "')'");
        return build_postfix(cx, tree_link(cx, tree_new(cx, tok.text, tok.pos, ""), operand, 0, 0));
    }
        if ((bool)((bool)((bool)STKT_EQ(tok.kind, TokenKind_TokNot) || (bool)STKT_EQ(tok.kind, TokenKind_TokMinus)) || (bool)STKT_EQ(tok.kind, TokenKind_TokTilde))) {
        int32_t negated = build_primary(cx);
        return tree_link(cx, tree_new(cx, "unary", tok.pos, tok.text), negated, 0, 0);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokLambda)) {
        build_expect(cx, TokenKind_TokColon, "':'");
        int32_t ret_type = build_type(cx);
        int32_t params = build_params(cx);
        int32_t body = build_block(cx);
        return tree_link(cx, tree_new(cx, "lambda", tok.pos, ""), params, ret_type, body);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokLBracket)) {
        int32_t elems = build_values(cx, TokenKind_TokRBracket, "']'");
        return tree_link(cx, tree_new(cx, "list", tok.pos, ""), elems, 0, 0);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokLParen)) {
        Token inside = build_peek(cx);
        Token after = next_token(cx.src, inside.next_pos);
        if ((bool)(is_primitive_type(inside.text) && (bool)STKT_EQ(after.kind, TokenKind_TokRParen))) {
        int32_t target = build_type(cx);
        build_expect(cx, TokenKind_TokRParen, "')'");
        int32_t converted = build_primary(cx);
        return tree_link(cx, tree_new(cx, "cast", tok.pos, ""), target, converted, 0);
    }
        int32_t group = build_value(cx);
        build_expect(cx, TokenKind_TokRParen, "')'");
        return build_postfix(cx, group);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokOnkey)) {
        return build_scan(cx, tok.pos);
    }
        if (build_accept(cx, TokenKind_TokLParen)) {
        int32_t args = build_values(cx, TokenKind_TokRParen, "')'");
        return build_postfix(cx, tree_link(cx, tree_new(cx, "call", tok.pos, tok.text), args, 0, 0));
    }
        return build_postfix(cx, tree_new(cx, "name", tok.pos, tok.text));
}

int32_t build_level(TokenKind kind) {
        if ((bool)((bool)((bool)STKT_EQ(kind, TokenKind_TokStar) || (bool)STKT_EQ(kind, TokenKind_TokSlash)) || (bool)STKT_EQ(kind, TokenKind_TokPercent))) {
        return 10;
    }
        if ((bool)((bool)STKT_EQ(kind, TokenKind_TokPlus) || (bool)STKT_EQ(kind, TokenKind_TokMinus))) {
        return 9;
    }
        if ((bool)((bool)STKT_EQ(kind, TokenKind_TokShl) || (bool)STKT_EQ(kind, TokenKind_TokShr))) {
        return 8;
    }
        if ((bool)((bool)((bool)((bool)STKT_EQ(kind, TokenKind_TokLt) || (bool)STKT_EQ(kind, TokenKind_TokGt)) || (bool)STKT_EQ(kind, TokenKind_TokLe)) || (bool)STKT_EQ(kind, TokenKind_TokGe))) {
        return 7;
    }
        if ((bool)((bool)STKT_EQ(kind, TokenKind_TokEq) || (bool)STKT_EQ(kind, TokenKind_TokNe))) {
        return 6;
    }
        if ((bool)STKT_EQ(kind, TokenKind_TokAmp)) {
        return 5;
    }
        if ((bool)STKT_EQ(kind, TokenKind_TokCaret)) {
        return 4;
    }
        if ((bool)STKT_EQ(kind, TokenKind_TokPipe)) {
        return 3;
    }
        if ((bool)STKT_EQ(kind, TokenKind_TokAnd)) {
        return 2;
    }
        if ((bool)STKT_EQ(kind, TokenKind_TokOr)) {
        return 1;
    }
        return 0;
}

int32_t build_binary(CheckCtx cx, int32_t level) {
        int32_t left = build_primary(cx);
        while (((bool)1)) {
        Token op = build_peek(cx);
        int32_t op_level = build_level(op.kind);
        if ((bool)((bool)STKT_EQ(op_level, 0) || (bool)(op_level < level))) {
        return left;
    }
        build_goto(cx, op.next_pos);
        int32_t right = build_binary(cx, STKT_ADD(op_level, 1));
        left = tree_link(cx, tree_new(cx, "binary", op.pos, op.text), left, right, 0);
    }
        return left;
}

int32_t build_value(CheckCtx cx) {
        int32_t cond = build_binary(cx, 1);
        Token tok = build_peek(cx);
        if (((bool)(!build_accept(cx, TokenKind_TokQuestion)))) {
        return cond;
    }
        int32_t if_true = build_value(cx);
        build_expect(cx, TokenKind_TokColon, "':'");
        int32_t if_false = build_value(cx);
        return tree_link(cx, tree_new(cx, "ternary", tok.pos, ""), cond, if_true, if_false);
}

int32_t build_block(CheckCtx cx) {
        Token open = build_expect(cx, TokenKind_TokLBrace, "'{'");
        int32_t first = 0;
        int32_t last = 0;
        while (((bool)(!build_accept(cx, TokenKind_TokRBrace)))) {
        Token tok = build_peek(cx);
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokEof)) {
        build_unexpected(cx, tok, "'}'");
        break;
    }
        int32_t stmt = build_stmt(cx);
        if ((bool)STKT_EQ(first, 0)) {
        first = stmt;
    } else {
        tree_set_next(cx, last, stmt);
    }
        last = stmt;
    }
        return tree_link(cx, tree_new(cx, "block", open.pos, ""), first, 0, 0);
}

int32_t build_let(CheckCtx cx) {
        build_expect(cx, TokenKind_TokLet, "'let'");
        Token name = build_expect(cx, TokenKind_TokIdent, "a name");
        if (build_accept(cx, TokenKind_TokLBracket)) {
        int32_t size = build_value(cx);
        build_expect(cx, TokenKind_TokRBracket, "']'");
        build_expect(cx, TokenKind_TokColon, "':'");
        int32_t elem_type = build_type(cx);
        int32_t elems = 0;
        if (build_accept(cx, TokenKind_TokAssign)) {
        elems = build_value(cx);
    }
        return tree_link(cx, tree_new(cx, "array", name.pos, name.text), elem_type, size, elems);
    }
        int32_t node = tree_new(cx, "let", name.pos, name.text);
        int32_t var_type = 0;
        if (build_accept(cx, TokenKind_TokColon)) {
        var_type = build_type(cx);
        if (((bool)(!build_accept(cx, TokenKind_TokAssign)))) {
        return tree_link(cx, node, var_type, 0, 0);
    }
    } else {
        build_expect(cx, TokenKind_TokAssign, "':' or '='");
    }
        Token tok = build_peek(cx);
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokLBrace)) {
        build_goto(cx, tok.next_pos);
        build_expect(cx, TokenKind_TokRBrace, "'}' (a map starts empty)");
        return tree_link(cx, node, var_type, tree_new(cx, "map", tok.pos, ""), 0);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokHMap)) {
        build_goto(cx, tok.next_pos);
        build_expect(cx, TokenKind_TokLParen, "'('");
        build_expect(cx, TokenKind_TokRParen, "')'");
        return tree_link(cx, node, var_type, tree_new(cx, "map", tok.pos, ""), 0);
    }
        return tree_link(cx, node, var_type, build_value(cx), 0);
}

int32_t build_expr_stmt(CheckCtx cx) {
        int32_t target = build_value(cx);
        Token tok = build_peek(cx);
        if (build_accept(cx, TokenKind_TokAssign)) {
        return tree_link(cx, tree_new(cx, "assign", tok.pos, ""), target, build_value(cx), 0);
    }
        return tree_link(cx, tree_new(cx, "expr", tok.pos, ""), target, 0, 0);
}

int32_t build_if(CheckCtx cx) {
        Token tok = build_expect(cx, TokenKind_TokIf, "'if'");
        int32_t cond = build_binary(cx, 1);
        int32_t then_block = build_block(cx);
        int32_t else_part = 0;
        if (build_accept(cx, TokenKind_TokElse)) {
        Token after = build_peek(cx);
        if ((bool)STKT_EQ(after.kind, TokenKind_TokIf)) {
        else_part = build_if(cx);
    } else {
        else_part = build_block(cx);
    }
    }
        return tree_link(cx, tree_new(cx, "if", tok.pos, ""), cond, then_block, else_part);
}

int32_t build_for_part(CheckCtx cx) {
        Token tok = build_peek(cx);
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokLet)) {
        return build_let(cx);
    }
        return build_expr_stmt(cx);
}

int32_t build_for(CheckCtx cx) {
        Token tok = build_expect(cx, TokenKind_TokFor, "'for'");
        Token name = build_peek(cx);
        Token after = next_token(cx.src, name.next_pos);
        if ((bool)((bool)STKT_EQ(name.kind, TokenKind_TokIdent) && (bool)STKT_EQ(after.kind, TokenKind_TokIn))) {
        build_goto(cx, after.next_pos);
        int32_t coll = build_binary(cx, 1);
        int32_t in_body = build_block(cx);
        return tree_link(cx, tree_new(cx, "forin", name.pos, name.text), coll, in_body, 0);
    }
        bool has_paren = build_accept(cx, TokenKind_TokLParen);
        int32_t init = build_for_part(cx);
        build_expect(cx, TokenKind_TokSemicolon, "';'");
        int32_t cond = build_binary(cx, 1);
        build_expect(cx, TokenKind_TokSemicolon, "';'");
        int32_t last_part = build_for_part(cx);
        tree_set_next(cx, cond, last_part);
        if (has_paren) {
        build_expect(cx, TokenKind_TokRParen, "')'");
    }
        int32_t body = build_block(cx);
        return tree_link(cx, tree_new(cx, "for", tok.pos, ""), init, cond, body);
}

int32_t build_match(CheckCtx cx) {
        Token tok = build_expect(cx, TokenKind_TokMatch, "'match'");
        int32_t value = build_binary(cx, 1);
        build_expect(cx, TokenKind_TokLBrace, "'{'");
        int32_t first = 0;
        int32_t last = 0;
        while (((bool)(!build_accept(cx, TokenKind_TokRBrace)))) {
        Token start = build_peek(cx);
        int32_t target = 0;
        if (((bool)(!build_accept(cx, TokenKind_TokDefault)))) {
        build_expect(cx, TokenKind_TokCase, "'case' or '}'");
        Token wanted = build_peek(cx);
        if ((bool)((bool)STKT_EQ(wanted.kind, TokenKind_TokDefault) || (bool)STKT_EQ(wanted.text, "_"))) {
        build_goto(cx, wanted.next_pos);
    } else {
        target = build_binary(cx, 1);
    }
    }
        int32_t body = build_block(cx);
        int32_t branch = tree_link(cx, tree_new(cx, "case", start.pos, ""), target, body, 0);
        if ((bool)STKT_EQ(first, 0)) {
        first = branch;
    } else {
        tree_set_next(cx, last, branch);
    }
        last = branch;
        if ((bool)STKT_EQ(tree_get(cx.state, state_failed()), 1)) {
        break;
    }
    }
        return tree_link(cx, tree_new(cx, "match", tok.pos, ""), value, first, 0);
}

int32_t build_struct(CheckCtx cx) {
        build_expect(cx, TokenKind_TokType, "'type'");
        Token name = build_expect(cx, TokenKind_TokIdent, "a name");
        build_expect(cx, TokenKind_TokLBrace, "'{'");
        int32_t first = 0;
        int32_t last = 0;
        while (((bool)(!build_accept(cx, TokenKind_TokRBrace)))) {
        Token tok = build_peek(cx);
        if ((bool)(((bool)(!is_word(tok.text))) || (bool)STKT_EQ(tok.kind, TokenKind_TokUnknown))) {
        build_unexpected(cx, tok, "a field name or '}'");
        break;
    }
        build_goto(cx, tok.next_pos);
        build_expect(cx, TokenKind_TokColon, "':'");
        int32_t field_type = build_type(cx);
        int32_t item = tree_link(cx, tree_new(cx, "field", tok.pos, tok.text), field_type, 0, 0);
        if ((bool)STKT_EQ(first, 0)) {
        first = item;
    } else {
        tree_set_next(cx, last, item);
    }
        last = item;
        build_accept(cx, TokenKind_TokComma);
    }
        return tree_link(cx, tree_new(cx, "struct", name.pos, name.text), first, 0, 0);
}

int32_t build_enum(CheckCtx cx) {
        build_expect(cx, TokenKind_TokEnum, "'enum'");
        Token name = build_expect(cx, TokenKind_TokIdent, "a name");
        build_expect(cx, TokenKind_TokLBrace, "'{'");
        int32_t first = 0;
        int32_t last = 0;
        while (((bool)(!build_accept(cx, TokenKind_TokRBrace)))) {
        Token tok = build_expect(cx, TokenKind_TokIdent, "a name or '}'");
        if ((bool)STKT_EQ(tree_get(cx.state, state_failed()), 1)) {
        break;
    }
        int32_t item = tree_new(cx, "variant", tok.pos, tok.text);
        if ((bool)STKT_EQ(first, 0)) {
        first = item;
    } else {
        tree_set_next(cx, last, item);
    }
        last = item;
        build_accept(cx, TokenKind_TokComma);
    }
        return tree_link(cx, tree_new(cx, "enum", name.pos, name.text), first, 0, 0);
}

int32_t build_stmt(CheckCtx cx) {
        Token tok = build_peek(cx);
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokLet)) {
        return build_let(cx);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokIf)) {
        return build_if(cx);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokFor)) {
        return build_for(cx);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokMatch)) {
        return build_match(cx);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokType)) {
        return build_struct(cx);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokEnum)) {
        return build_enum(cx);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokConst)) {
        build_goto(cx, tok.next_pos);
        Token name = build_expect(cx, TokenKind_TokIdent, "a name");
        build_expect(cx, TokenKind_TokColon, "':'");
        int32_t const_type = build_type(cx);
        build_expect(cx, TokenKind_TokAssign, "'='");
        return tree_link(cx, tree_new(cx, "const", name.pos, name.text), const_type, build_value(cx), 0);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokAppend)) {
        build_goto(cx, tok.next_pos);
        build_expect(cx, TokenKind_TokLParen, "'('");
        int32_t target = build_value(cx);
        build_expect(cx, TokenKind_TokComma, "','");
        int32_t added = build_value(cx);
        build_expect(cx, TokenKind_TokRParen, "')'");
        return tree_link(cx, tree_new(cx, "append", tok.pos, ""), target, added, 0);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokOnscreen)) {
        build_goto(cx, tok.next_pos);
        return tree_link(cx, tree_new(cx, "onscreen", tok.pos, ""), build_value(cx), 0, 0);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokReturn)) {
        build_goto(cx, tok.next_pos);
        Token after = build_peek(cx);
        int32_t result = 0;
        if (starts_value(after.kind)) {
        result = build_value(cx);
    }
        return tree_link(cx, tree_new(cx, "return", tok.pos, ""), result, 0, 0);
    }
        if ((bool)((bool)STKT_EQ(tok.kind, TokenKind_TokBreak) || (bool)STKT_EQ(tok.kind, TokenKind_TokContinue))) {
        build_goto(cx, tok.next_pos);
        return tree_new(cx, tok.text, tok.pos, "");
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokWhile)) {
        build_goto(cx, tok.next_pos);
        int32_t cond = build_binary(cx, 1);
        int32_t while_body = build_block(cx);
        return tree_link(cx, tree_new(cx, "while", tok.pos, ""), cond, while_body, 0);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokLoop)) {
        build_goto(cx, tok.next_pos);
        int32_t times = build_binary(cx, 1);
        int32_t every = 0;
        if (build_accept(cx, TokenKind_TokStep)) {
        every = build_binary(cx, 1);
    }
        int32_t loop_body = build_block(cx);
        return tree_link(cx, tree_new(cx, "loop", tok.pos, ""), times, every, loop_body);
    }
        if (((bool)(!starts_value(tok.kind)))) {
        build_unexpected(cx, tok, "a statement");
        return tree_new(cx, "break", tok.pos, "");
    }
        return build_expr_stmt(cx);
}

int32_t build_fn(CheckCtx cx) {
        build_expect(cx, TokenKind_TokProc, "'fn'");
        Token name = build_expect(cx, TokenKind_TokIdent, "a name");
        build_expect(cx, TokenKind_TokColon, "':' and the result type");
        int32_t ret_type = build_type(cx);
        int32_t params = build_params(cx);
        int32_t body = build_block(cx);
        return tree_link(cx, tree_new(cx, "fn", name.pos, name.text), params, ret_type, body);
}

int32_t build_top(CheckCtx cx) {
        Token tok = build_peek(cx);
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokProc)) {
        return build_fn(cx);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokSync)) {
        build_goto(cx, tok.next_pos);
        Token path = build_expect(cx, TokenKind_TokStr, "a module name in quotes");
        int32_t alias = 0;
        if (build_accept(cx, TokenKind_TokAs)) {
        Token alias_name = build_expect(cx, TokenKind_TokIdent, "a name");
        alias = tree_new(cx, "alias", alias_name.pos, alias_name.text);
    }
        if ((bool)((bool)STKT_EQ(alias, 0) && (bool)STKT_EQ(path.text, "\"http\""))) {
        alias = tree_new(cx, "alias", path.pos, "http");
    }
        if ((bool)((bool)STKT_EQ(alias, 0) && (bool)STKT_EQ(path.text, "\"ws\""))) {
        alias = tree_new(cx, "alias", path.pos, "ws");
    }
        return tree_link(cx, tree_new(cx, "incl", path.pos, path.text), alias, 0, 0);
    }
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokExport)) {
        build_goto(cx, tok.next_pos);
        Token decl = build_peek(cx);
        if ((bool)STKT_EQ(decl.kind, TokenKind_TokProc)) {
        return tree_link(cx, tree_new(cx, "export", tok.pos, ""), build_fn(cx), 0, 0);
    }
        if ((bool)STKT_EQ(decl.kind, TokenKind_TokType)) {
        return tree_link(cx, tree_new(cx, "export", tok.pos, ""), build_struct(cx), 0, 0);
    }
        if ((bool)STKT_EQ(decl.kind, TokenKind_TokEnum)) {
        return tree_link(cx, tree_new(cx, "export", tok.pos, ""), build_enum(cx), 0, 0);
    }
        Token name = build_expect(cx, TokenKind_TokIdent, "'fn', 'type', 'enum' or a name");
        return tree_new(cx, "export", name.pos, name.text);
    }
        return build_stmt(cx);
}

int32_t build_tree(CheckCtx cx) {
        tree_set(cx.state, state_pos(), 0);
        tree_set(cx.state, state_failed(), 0);
        int32_t first = 0;
        int32_t last = 0;
        while (((bool)1)) {
        Token tok = build_peek(cx);
        if ((bool)STKT_EQ(tok.kind, TokenKind_TokEof)) {
        break;
    }
        int32_t stmt = build_top(cx);
        if ((bool)STKT_EQ(first, 0)) {
        first = stmt;
    } else {
        tree_set_next(cx, last, stmt);
    }
        last = stmt;
    }
        return tree_link(cx, tree_new(cx, "program", 0, ""), first, 0, 0);
}


#undef STKT_FILE
#define STKT_FILE "compiler/main.stkt"
#undef STKT_FILE
#define STKT_FILE "compiler/check.stkt"
void check_fail_at(CheckCtx cx, int32_t pos, char* msg) {
        tree_push_str(cx.errs, diag_format(cx.path, cx.src, pos, "type error", msg));
}

void check_fail(CheckCtx cx, int32_t id, char* msg) {
        check_fail_at(cx, tree_start(cx, id), msg);
}

bool check_starts(char* text, char* start) {
        return (bool)((bool)(STKT_LEN(text) >= STKT_LEN(start)) && (bool)STKT_EQ(stkt_str_slice(text, 0, STKT_LEN(start)), start));
}

char* check_show(char* t) {
        if ((bool)STKT_EQ(t, "#int")) {
        return "i32";
    }
        if ((bool)STKT_EQ(t, "#float")) {
        return "f32";
    }
        if (check_starts(t, "array ")) {
        return STKT_ADD("an array of ", stkt_str_slice(t, 6, STKT_LEN(t)));
    }
        if (check_starts(t, "fn(")) {
        return "a function";
    }
        return t;
}

char* check_plural(int32_t n, char* word) {
        if ((bool)STKT_EQ(n, 1)) {
        return stkt_format("%s %s", STKT_STR(n), STKT_STR(word));
    }
        return stkt_format("%s %ss", STKT_STR(n), STKT_STR(word));
}

void check_mark(CheckCtx cx, int32_t pos, int32_t mark) {
        int32_t file_start = tree_get(cx.mod_starts, tree_get(cx.state, state_file()));
        tree_set(cx.marks, STKT_ADD(file_start, pos), mark);
}

int32_t check_int_bits(char* t) {
        if ((bool)((bool)STKT_EQ(t, "i32") || (bool)STKT_EQ(t, "#int"))) {
        return 32;
    }
        if ((bool)STKT_EQ(t, "i64")) {
        return 64;
    }
        if ((bool)STKT_EQ(t, "i16")) {
        return 16;
    }
        if ((bool)STKT_EQ(t, "i8")) {
        return 8;
    }
        if ((bool)STKT_EQ(t, "u8")) {
        return 0 - 8;
    }
        if ((bool)STKT_EQ(t, "u16")) {
        return 0 - 16;
    }
        if ((bool)STKT_EQ(t, "u32")) {
        return 0 - 32;
    }
        if ((bool)STKT_EQ(t, "u64")) {
        return 0 - 64;
    }
        return 0;
}

bool check_is_float(char* t) {
        return (bool)((bool)((bool)STKT_EQ(t, "f32") || (bool)STKT_EQ(t, "f64")) || (bool)STKT_EQ(t, "#float"));
}

bool check_is_number(char* t) {
        return (bool)((bool)!STKT_EQ(check_int_bits(t), 0) || check_is_float(t));
}

bool check_is_list(char* t) {
        return (bool)((bool)(STKT_LEN(t) > 2) && (bool)STKT_EQ(t[__stkt_at(0, STKT_COUNT(t), STKT_FILE, 81)], '['));
}

bool check_is_map(char* t) {
        return check_starts(t, "hmap[");
}

bool check_is_str(char* t) {
        return (bool)((bool)STKT_EQ(t, "str") || check_starts(t, "str["));
}

char* check_map_value(char* t) {
        return stkt_str_slice(t, 10, STKT_LEN(t) - 1);
}

int32_t check_def_private() {
        return 1;
}

int32_t check_def_fn() {
        return 2;
}

int32_t check_def_struct() {
        return 3;
}

int32_t check_def_enum() {
        return 4;
}

int32_t check_def_alias() {
        return 5;
}

int32_t check_def_kind(CheckCtx cx, int32_t def) {
        return tree_get(cx.def_info, def * 4);
}

int32_t check_def_first(CheckCtx cx, int32_t def) {
        return tree_get(cx.def_info, STKT_ADD(def * 4, 1));
}

int32_t check_def_count(CheckCtx cx, int32_t def) {
        return tree_get(cx.def_info, STKT_ADD(def * 4, 2));
}

int32_t check_def_file(CheckCtx cx, int32_t def) {
        return tree_get(cx.def_info, STKT_ADD(def * 4, 3));
}

int32_t check_find_def(CheckCtx cx, char* name, char* what) {
        int32_t n = tree_count(cx.def_names);
        int32_t i = 0;
        while ((bool)(i < n)) {
        if ((bool)STKT_EQ(tree_str(cx.def_names, i), name)) {
        int32_t k = check_def_kind(cx, i);
        if ((bool)((bool)STKT_EQ(what, "fn") && ((bool)((bool)STKT_EQ(k, check_def_fn()) || (bool)STKT_EQ(k, check_def_private()))))) {
        return i;
    }
        if ((bool)((bool)STKT_EQ(what, "type") && ((bool)((bool)STKT_EQ(k, check_def_struct()) || (bool)STKT_EQ(k, check_def_enum()))))) {
        return i;
    }
        if ((bool)((bool)((bool)STKT_EQ(what, "alias") && (bool)STKT_EQ(k, check_def_alias())) && (bool)STKT_EQ(check_def_file(cx, i), tree_get(cx.state, state_file())))) {
        return i;
    }
    }
        i = STKT_ADD(i, 1);
    }
        return 0 - 1;
}

bool check_is_enum(CheckCtx cx, char* t) {
        int32_t def = check_find_def(cx, t, "type");
        return (bool)((bool)(def >= 0) && (bool)STKT_EQ(check_def_kind(cx, def), check_def_enum()));
}

bool check_fits(CheckCtx cx, char* want, char* got) {
        if ((bool)((bool)((bool)STKT_EQ(want, got) || (bool)STKT_EQ(want, "error")) || (bool)STKT_EQ(got, "error"))) {
        return ((bool)1);
    }
        if ((bool)(check_is_str(want) && check_is_str(got))) {
        return ((bool)1);
    }
        int32_t want_bits = check_int_bits(want);
        int32_t got_bits = check_int_bits(got);
        if ((bool)STKT_EQ(got, "#int")) {
        return check_is_number(want);
    }
        if ((bool)STKT_EQ(got, "#float")) {
        return check_is_float(want);
    }
        if ((bool)STKT_EQ(got, "f32")) {
        return (bool)STKT_EQ(want, "f64");
    }
        if ((bool)((bool)STKT_EQ(got, "char") || ((bool)((bool)!STKT_EQ(want_bits, 0) && check_is_enum(cx, got))))) {
        return (bool)((bool)(want_bits >= 32) || ((bool)((bool)STKT_EQ(got, "char") && (bool)STKT_EQ(want_bits, 16))));
    }
        if ((bool)STKT_EQ(got_bits, 0)) {
        return ((bool)0);
    }
        if (check_is_float(want)) {
        return (bool)(((bool)((bool)((bool)STKT_EQ(want, "f64") && (bool)(got_bits <= 32)) && (bool)(got_bits >= 0 - 32))) || ((bool)((bool)(got_bits <= 16) && (bool)(got_bits >= 0 - 16))));
    }
        if ((bool)(got_bits > 0)) {
        return (bool)(want_bits > got_bits);
    }
        return (bool)((bool)(want_bits > 0 - got_bits) || (bool)(want_bits < got_bits));
}

char* check_number_pair(CheckCtx cx, char* left, char* right) {
        if ((bool)((bool)STKT_EQ(left, "error") || (bool)STKT_EQ(right, "error"))) {
        return "error";
    }
        char* l = left;
        char* r = right;
        if ((bool)((bool)STKT_EQ(l, "char") || check_is_enum(cx, l))) {
        l = "i32";
    }
        if ((bool)((bool)STKT_EQ(r, "char") || check_is_enum(cx, r))) {
        r = "i32";
    }
        if ((bool)(((bool)(!check_is_number(l))) || ((bool)(!check_is_number(r))))) {
        return "";
    }
        if ((bool)STKT_EQ(l, "#int")) {
        return r;
    }
        if ((bool)STKT_EQ(r, "#int")) {
        return l;
    }
        if (check_fits(cx, l, r)) {
        return l;
    }
        if (check_fits(cx, r, l)) {
        return r;
    }
        return "";
}

bool check_int_fits(char* digits, bool negative, char* t) {
        char* max = "";
        if ((bool)STKT_EQ(t, "i8")) {
        max = "127";
    }
        if ((bool)STKT_EQ(t, "i16")) {
        max = "32767";
    }
        if ((bool)STKT_EQ(t, "i32")) {
        max = "2147483647";
    }
        if ((bool)STKT_EQ(t, "i64")) {
        max = "9223372036854775807";
    }
        if (negative) {
        if ((bool)STKT_EQ(t, "i8")) {
        max = "128";
    }
        if ((bool)STKT_EQ(t, "i16")) {
        max = "32768";
    }
        if ((bool)STKT_EQ(t, "i32")) {
        max = "2147483648";
    }
        if ((bool)STKT_EQ(t, "i64")) {
        max = "9223372036854775808";
    }
    }
        if ((bool)STKT_EQ(t, "u8")) {
        max = "255";
    }
        if ((bool)STKT_EQ(t, "u16")) {
        max = "65535";
    }
        if ((bool)STKT_EQ(t, "u32")) {
        max = "4294967295";
    }
        if ((bool)STKT_EQ(t, "u64")) {
        max = "18446744073709551615";
    }
        if ((bool)STKT_EQ(STKT_LEN(max), 0)) {
        return ((bool)1);
    }
        int32_t start = 0;
        while ((bool)((bool)(start < STKT_LEN(digits) - 1) && (bool)STKT_EQ(digits[__stkt_at(start, STKT_COUNT(digits), STKT_FILE, 206)], '0'))) {
        start = STKT_ADD(start, 1);
    }
        if ((bool)(negative && (bool)(check_int_bits(t) < 0))) {
        return (bool)STKT_EQ(digits[__stkt_at(start, STKT_COUNT(digits), STKT_FILE, 210)], '0');
    }
        int32_t size = STKT_LEN(digits) - start;
        if ((bool)!STKT_EQ(size, STKT_LEN(max))) {
        return (bool)(size < STKT_LEN(max));
    }
        int32_t i = 0;
        while ((bool)(i < size)) {
        if ((bool)!STKT_EQ(digits[__stkt_at(STKT_ADD(start, i), STKT_COUNT(digits), STKT_FILE, 218)], max[__stkt_at(i, STKT_COUNT(max), STKT_FILE, 218)])) {
        return (bool)(digits[__stkt_at(STKT_ADD(start, i), STKT_COUNT(digits), STKT_FILE, 219)] < max[__stkt_at(i, STKT_COUNT(max), STKT_FILE, 219)]);
    }
        i = STKT_ADD(i, 1);
    }
        return ((bool)1);
}

void check_match(CheckCtx cx, char* want, char* got, int32_t id, char* what) {
        char* shown_got = check_show(got);
        char* shown_want = check_show(want);
        if (((bool)(!check_fits(cx, want, got)))) {
        if ((bool)STKT_EQ(got, "void")) {
        check_fail(cx, id, stkt_format("%s is %s but this gives no value", STKT_STR(what), STKT_STR(shown_want)));
        return;
    }
        char* hint = "";
        if ((bool)(check_is_number(want) && ((bool)(check_is_number(got) || (bool)STKT_EQ(got, "char"))))) {
        hint = stkt_format(", write (%s) in front to convert it", STKT_STR(shown_want));
    }
        check_fail(cx, id, stkt_format("%s is %s but this value is %s%s", STKT_STR(what), STKT_STR(shown_want), STKT_STR(shown_got), STKT_STR(hint)));
        return;
    }
        if ((bool)((bool)STKT_EQ(got, "#int") && (bool)!STKT_EQ(check_int_bits(want), 0))) {
        int32_t number = id;
        bool negative = ((bool)0);
        if ((bool)((bool)STKT_EQ(tree_kind(cx, id), "unary") && (bool)STKT_EQ(tree_text(cx, id), "-"))) {
        negative = ((bool)1);
        number = tree_a(cx, id);
    }
        char* digits = tree_text(cx, number);
        if ((bool)((bool)STKT_EQ(tree_kind(cx, number), "int") && ((bool)(!check_int_fits(digits, negative, want))))) {
        if (negative) {
        digits = STKT_ADD("-", digits);
    }
        check_fail(cx, id, stkt_format("%s does not fit in %s", STKT_STR(digits), STKT_STR(shown_want)));
    }
    }
}

void check_want(CheckCtx cx, char* want, int32_t id, char* what) {
        char* got = check_expr(cx, id);
        check_match(cx, want, got, id, what);
}

void check_elems(CheckCtx cx, char* want, int32_t first) {
        int32_t elem = first;
        while ((bool)!STKT_EQ(elem, 0)) {
        check_want(cx, want, elem, "an element");
        elem = tree_next(cx, elem);
    }
}

void check_cond(CheckCtx cx, int32_t id) {
        char* t = check_expr(cx, id);
        char* shown = check_show(t);
        if ((bool)((bool)!STKT_EQ(t, "bool") && (bool)!STKT_EQ(t, "error"))) {
        check_fail(cx, id, stkt_format("a condition must be bool but this value is %s", STKT_STR(shown)));
    }
}

void check_whole(CheckCtx cx, int32_t id, char* what) {
        char* t = check_expr(cx, id);
        char* shown = check_show(t);
        if ((bool)((bool)((bool)((bool)STKT_EQ(check_int_bits(t), 0) && (bool)!STKT_EQ(t, "error")) && (bool)!STKT_EQ(t, "char")) && ((bool)(!check_is_enum(cx, t))))) {
        check_fail(cx, id, stkt_format("%s must be a whole number but this value is %s", STKT_STR(what), STKT_STR(shown)));
    }
}

void check_printable(CheckCtx cx, int32_t id) {
        char* t = check_expr(cx, id);
        char* shown = check_show(t);
        if ((bool)STKT_EQ(t, "void")) {
        check_fail(cx, id, "this gives no value to show");
        return;
    }
        if ((bool)((bool)((bool)((bool)((bool)(((bool)(!check_is_number(t))) && ((bool)(!check_is_str(t)))) && (bool)!STKT_EQ(t, "bool")) && (bool)!STKT_EQ(t, "char")) && (bool)!STKT_EQ(t, "error")) && ((bool)(!check_is_enum(cx, t))))) {
        check_fail(cx, id, stkt_format("a value of type %s cannot be shown", STKT_STR(shown)));
    }
}

char* check_type(CheckCtx cx, int32_t id) {
        char* t = tree_text(cx, id);
        int32_t pos = tree_pos(cx, id);
        if ((bool)(is_primitive_type(t) || check_starts(t, "str["))) {
        return t;
    }
        if (check_is_list(t)) {
        char* elem = stkt_str_slice(t, 1, STKT_LEN(t) - 1);
        if ((bool)(((bool)(!is_primitive_type(elem))) && (bool)(check_find_def(cx, elem, "type") < 0))) {
        if ((bool)((bool)((bool)(is_alpha(elem[__stkt_at(0, STKT_COUNT(elem), STKT_FILE, 316)]) && (bool)!STKT_EQ(elem, "void")) && ((bool)(!check_starts(elem, "hmap[")))) && ((bool)(!check_starts(elem, "str["))))) {
        check_fail_at(cx, pos, stkt_format("there is no type '%s'", STKT_STR(elem)));
    } else {
        check_fail_at(cx, pos, stkt_format("lists of %s are not supported yet", STKT_STR(elem)));
    }
        return "error";
    }
        return t;
    }
        if (check_is_map(t)) {
        if ((bool)((bool)!STKT_EQ(t, "hmap[str: i32]") && (bool)!STKT_EQ(t, "hmap[str: str]"))) {
        check_fail_at(cx, pos, stkt_format("%s is not supported yet, only hmap[str: i32] and hmap[str: str]", STKT_STR(t)));
        return "error";
    }
        return t;
    }
        if ((bool)(check_find_def(cx, t, "type") < 0)) {
        if ((bool)STKT_EQ(t, "void")) {
        check_fail_at(cx, pos, "void is only for functions that return nothing");
    } else {
        check_fail_at(cx, pos, stkt_format("there is no type '%s'", STKT_STR(t)));
    }
        return "error";
    }
        return t;
}

void check_name(CheckCtx cx, int32_t pos, char* name) {
        char* reserved = " auto char double extern float goto inline int long register restrict return short signed sizeof static struct switch typedef union unsigned volatile while do main bool true false NULL stdin stdout stderr ";
        if ((bool)((bool)(stkt_str_contains(reserved, STKT_ADD(STKT_ADD(" ", name), " ")) || check_starts(name, "__")) || check_starts(name, "STKT_"))) {
        check_fail_at(cx, pos, stkt_format("'%s' is reserved, use another name", STKT_STR(name)));
    }
}

void check_declare(CheckCtx cx, int32_t pos, char* name, char* t, int32_t info) {
        check_name(cx, pos, name);
        int32_t n = tree_count(cx.var_names);
        int32_t i = tree_get(cx.state, state_block());
        while ((bool)(i < n)) {
        if ((bool)STKT_EQ(tree_str(cx.var_names, i), name)) {
        check_fail_at(cx, pos, stkt_format("'%s' is already defined in this block", STKT_STR(name)));
    }
        i = STKT_ADD(i, 1);
    }
        tree_push_str(cx.var_names, name);
        tree_push_str(cx.var_types, t);
        tree_push(cx.var_info, info);
}

int32_t check_find_var(CheckCtx cx, char* name) {
        int32_t i = tree_count(cx.var_names) - 1;
        while ((bool)(i >= tree_get(cx.state, state_floor()))) {
        if ((bool)STKT_EQ(tree_str(cx.var_names, i), name)) {
        return i;
    }
        i = i - 1;
    }
        return 0 - 1;
}

void check_unknown(CheckCtx cx, int32_t id, char* name) {
        int32_t i = tree_get(cx.state, state_floor()) - 1;
        while ((bool)(i >= 0)) {
        if ((bool)STKT_EQ(tree_str(cx.var_names, i), name)) {
        check_fail(cx, id, stkt_format("'%s' is outside this function, pass it as a parameter", STKT_STR(name)));
        return;
    }
        i = i - 1;
    }
        check_fail(cx, id, stkt_format("'%s' is not defined", STKT_STR(name)));
}

int32_t check_find_fn(CheckCtx cx, char* name) {
        char* alias = tree_str(cx.mod_aliases, tree_get(cx.state, state_file()));
        if ((bool)(STKT_LEN(alias) > 0)) {
        int32_t own = check_find_def(cx, STKT_ADD(STKT_ADD(alias, "."), name), "fn");
        if ((bool)(own >= 0)) {
        return own;
    }
    }
        return check_find_def(cx, name, "fn");
}

char* check_fn_type(CheckCtx cx, int32_t def) {
        char* params = "";
        int32_t i = check_def_first(cx, def);
        int32_t end = STKT_ADD(i, check_def_count(cx, def));
        while ((bool)(i < end)) {
        if ((bool)(STKT_LEN(params) > 0)) {
        params = STKT_ADD(params, ", ");
    }
        char* param_type = tree_str(cx.mem_types, i);
        params = STKT_ADD(params, param_type);
        i = STKT_ADD(i, 1);
    }
        char* ret_type = tree_str(cx.def_types, def);
        return STKT_ADD(STKT_ADD(STKT_ADD("fn(", params), ") -> "), ret_type);
}

void check_args(CheckCtx cx, int32_t def, char* name, int32_t pos, int32_t self, char* self_type, int32_t args) {
        int32_t count = check_def_count(cx, def);
        int32_t given = 0;
        if ((bool)!STKT_EQ(self, 0)) {
        given = 1;
    }
        int32_t arg = args;
        while ((bool)!STKT_EQ(arg, 0)) {
        given = STKT_ADD(given, 1);
        arg = tree_next(cx, arg);
    }
        if ((bool)!STKT_EQ(given, count)) {
        char* needed = check_plural(count, "argument");
        check_fail_at(cx, pos, stkt_format("%s() needs %s, got %s", STKT_STR(name), STKT_STR(needed), STKT_STR(given)));
    }
        int32_t i = check_def_first(cx, def);
        int32_t end = STKT_ADD(i, count);
        if ((bool)((bool)!STKT_EQ(self, 0) && (bool)(i < end))) {
        char* self_name = tree_str(cx.mem_names, i);
        check_match(cx, tree_str(cx.mem_types, i), self_type, self, stkt_format("'%s'", STKT_STR(self_name)));
        i = STKT_ADD(i, 1);
    }
        arg = args;
        while ((bool)!STKT_EQ(arg, 0)) {
        if ((bool)((bool)(i < end) && (bool)STKT_EQ(given, count))) {
        char* param_name = tree_str(cx.mem_names, i);
        check_want(cx, tree_str(cx.mem_types, i), arg, stkt_format("'%s'", STKT_STR(param_name)));
    } else {
        char* extra = check_expr(cx, arg);
    }
        i = STKT_ADD(i, 1);
        arg = tree_next(cx, arg);
    }
}

void check_rest(CheckCtx cx, int32_t args) {
        int32_t arg = args;
        while ((bool)!STKT_EQ(arg, 0)) {
        char* ignored = check_expr(cx, arg);
        arg = tree_next(cx, arg);
    }
}

char* check_call_def(CheckCtx cx, int32_t def, char* name, int32_t pos, int32_t self, char* self_type, int32_t args) {
        int32_t file = check_def_file(cx, def);
        if ((bool)((bool)STKT_EQ(check_def_kind(cx, def), check_def_private()) && (bool)!STKT_EQ(file, tree_get(cx.state, state_file())))) {
        char* owner = tree_str(cx.mod_paths, file);
        check_fail_at(cx, pos, stkt_format("%s() is private to %s, write 'export fn' there to use it here", STKT_STR(name), STKT_STR(owner)));
    }
        check_args(cx, def, name, pos, self, self_type, args);
        return tree_str(cx.def_types, def);
}

char* check_call_value(CheckCtx cx, char* t, char* name, int32_t pos, int32_t args) {
        if ((bool)STKT_EQ(t, "error")) {
        check_rest(cx, args);
        return "error";
    }
        if (((bool)(!check_starts(t, "fn(")))) {
        char* shown = check_show(t);
        check_fail_at(cx, pos, stkt_format("'%s' is %s, not a function", STKT_STR(name), STKT_STR(shown)));
        check_rest(cx, args);
        return "error";
    }
        int32_t arrow = 3;
        while ((bool)!STKT_EQ(t[__stkt_at(arrow, STKT_COUNT(t), STKT_FILE, 491)], ')')) {
        arrow = STKT_ADD(arrow, 1);
    }
        int32_t count = 0;
        int32_t given = 0;
        int32_t start = 3;
        int32_t arg = args;
        while ((bool)(start < arrow)) {
        int32_t end = start;
        while ((bool)((bool)(end < arrow) && (bool)!STKT_EQ(t[__stkt_at(end, STKT_COUNT(t), STKT_FILE, 500)], ','))) {
        end = STKT_ADD(end, 1);
    }
        count = STKT_ADD(count, 1);
        if ((bool)!STKT_EQ(arg, 0)) {
        given = STKT_ADD(given, 1);
        check_want(cx, stkt_str_slice(t, start, end), arg, stkt_format("argument %s", STKT_STR(count)));
        arg = tree_next(cx, arg);
    }
        start = STKT_ADD(end, 2);
    }
        check_rest(cx, arg);
        while ((bool)!STKT_EQ(arg, 0)) {
        given = STKT_ADD(given, 1);
        arg = tree_next(cx, arg);
    }
        if ((bool)!STKT_EQ(given, count)) {
        char* needed = check_plural(count, "argument");
        check_fail_at(cx, pos, stkt_format("%s() needs %s, got %s", STKT_STR(name), STKT_STR(needed), STKT_STR(given)));
    }
        return stkt_str_slice(t, STKT_ADD(arrow, 5), STKT_LEN(t));
}

char* check_call(CheckCtx cx, int32_t id) {
        char* name = tree_text(cx, id);
        int32_t pos = tree_pos(cx, id);
        int32_t args = tree_a(cx, id);
        int32_t v = check_find_var(cx, name);
        if ((bool)(v >= 0)) {
        return check_call_value(cx, tree_str(cx.var_types, v), name, pos, args);
    }
        int32_t def = check_find_fn(cx, name);
        if ((bool)(def >= 0)) {
        return check_call_def(cx, def, name, pos, 0, "", args);
    }
        def = check_find_def(cx, name, "type");
        if ((bool)((bool)(def >= 0) && (bool)STKT_EQ(check_def_kind(cx, def), check_def_struct()))) {
        check_mark(cx, pos, mark_struct());
        check_args(cx, def, name, pos, 0, "", args);
        return name;
    }
        check_fail_at(cx, pos, stkt_format("there is no function '%s'", STKT_STR(name)));
        check_rest(cx, args);
        return "error";
}

char* check_map_method(CheckCtx cx, int32_t id, char* map_type) {
        char* name = tree_text(cx, id);
        int32_t pos = tree_pos(cx, id);
        int32_t args = tree_b(cx, id);
        char* value = check_map_value(map_type);
        int32_t count = 1;
        char* result = "";
        if ((bool)STKT_EQ(name, "get")) {
        result = value;
    }
        if ((bool)STKT_EQ(name, "has")) {
        result = "bool";
    }
        if ((bool)STKT_EQ(name, "set")) {
        result = "void";
        count = 2;
    }
        if ((bool)STKT_EQ(name, "keys")) {
        result = "[str]";
        count = 0;
    }
        if ((bool)STKT_EQ(STKT_LEN(result), 0)) {
        check_fail_at(cx, pos, stkt_format("a map has no '%s', only get, set, has and keys", STKT_STR(name)));
        check_rest(cx, args);
        return "error";
    }
        if ((bool)STKT_EQ(value, "str")) {
        check_mark(cx, pos, mark_map_str());
    } else {
        check_mark(cx, pos, mark_map_i32());
    }
        int32_t given = 0;
        int32_t arg = args;
        while ((bool)!STKT_EQ(arg, 0)) {
        given = STKT_ADD(given, 1);
        if ((bool)((bool)STKT_EQ(given, 1) && (bool)(count >= 1))) {
        check_want(cx, "str", arg, "the key");
    }
        if ((bool)((bool)STKT_EQ(given, 2) && (bool)STKT_EQ(count, 2))) {
        check_want(cx, value, arg, "the value");
    }
        arg = tree_next(cx, arg);
    }
        if ((bool)!STKT_EQ(given, count)) {
        char* needed = check_plural(count, "argument");
        check_fail_at(cx, pos, stkt_format("%s() needs %s, got %s", STKT_STR(name), STKT_STR(needed), STKT_STR(given)));
    }
        return result;
}

char* check_str_method(CheckCtx cx, int32_t id) {
        char* name = tree_text(cx, id);
        int32_t args = tree_b(cx, id);
        int32_t count = 1;
        char* result = "bool";
        if ((bool)STKT_EQ(name, "trim")) {
        result = "str";
        count = 0;
    }
        if ((bool)STKT_EQ(name, "split")) {
        result = "[str]";
    }
        int32_t given = 0;
        int32_t arg = args;
        while ((bool)!STKT_EQ(arg, 0)) {
        given = STKT_ADD(given, 1);
        check_want(cx, "str", arg, "the text");
        arg = tree_next(cx, arg);
    }
        if ((bool)!STKT_EQ(given, count)) {
        char* needed = check_plural(count, "argument");
        check_fail_at(cx, tree_pos(cx, id), stkt_format("%s() needs %s, got %s", STKT_STR(name), STKT_STR(needed), STKT_STR(given)));
    }
        return result;
}

int32_t check_c_math(char* name) {
        if ((bool)STKT_EQ(name, "pow")) {
        return 2;
    }
        if ((bool)((bool)((bool)((bool)((bool)STKT_EQ(name, "sqrt") || (bool)STKT_EQ(name, "floor")) || (bool)STKT_EQ(name, "ceil")) || (bool)STKT_EQ(name, "sin")) || (bool)STKT_EQ(name, "cos"))) {
        return 1;
    }
        return 0;
}

char* check_method(CheckCtx cx, int32_t id) {
        char* name = tree_text(cx, id);
        int32_t pos = tree_pos(cx, id);
        int32_t target = tree_a(cx, id);
        int32_t args = tree_b(cx, id);
        if ((bool)STKT_EQ(tree_kind(cx, target), "name")) {
        char* owner = tree_text(cx, target);
        if ((bool)(check_find_var(cx, owner) < 0)) {
        if ((bool)((bool)STKT_EQ(owner, "math") && (bool)(check_c_math(name) > 0))) {
        int32_t given = 0;
        int32_t arg = args;
        while ((bool)!STKT_EQ(arg, 0)) {
        given = STKT_ADD(given, 1);
        check_want(cx, "f64", arg, "the argument");
        arg = tree_next(cx, arg);
    }
        char* needed = check_plural(check_c_math(name), "argument");
        if ((bool)!STKT_EQ(given, check_c_math(name))) {
        check_fail_at(cx, pos, stkt_format("%s() needs %s, got %s", STKT_STR(name), STKT_STR(needed), STKT_STR(given)));
    }
        check_mark(cx, pos, mark_c_math());
        return "#float";
    }
        if ((bool)(check_find_def(cx, owner, "alias") >= 0)) {
        int32_t mod_fn = check_find_def(cx, STKT_ADD(STKT_ADD(owner, "."), name), "fn");
        if ((bool)(mod_fn < 0)) {
        check_fail_at(cx, pos, stkt_format("module '%s' has no function '%s'", STKT_STR(owner), STKT_STR(name)));
        check_rest(cx, args);
        return "error";
    }
        check_mark(cx, pos, mark_module());
        return check_call_def(cx, mod_fn, name, pos, 0, "", args);
    }
    }
    }
        char* t = check_expr(cx, target);
        if ((bool)STKT_EQ(t, "error")) {
        check_rest(cx, args);
        return "error";
    }
        if ((bool)(check_is_map(t) && ((bool)((bool)((bool)((bool)((bool)STKT_EQ(name, "get") || (bool)STKT_EQ(name, "set")) || (bool)STKT_EQ(name, "has")) || (bool)STKT_EQ(name, "keys")) || (bool)(check_find_fn(cx, name) < 0))))) {
        return check_map_method(cx, id, t);
    }
        if ((bool)((bool)((bool)STKT_EQ(name, "trim") || (bool)STKT_EQ(name, "split")) || (bool)STKT_EQ(name, "contains"))) {
        if (check_is_str(t)) {
        check_mark(cx, pos, mark_text());
        return check_str_method(cx, id);
    }
        char* shown = check_show(t);
        check_fail_at(cx, pos, stkt_format("%s() is for strings but this value is %s", STKT_STR(name), STKT_STR(shown)));
        check_rest(cx, args);
        return "error";
    }
        int32_t def = check_find_fn(cx, name);
        if ((bool)(def < 0)) {
        check_fail_at(cx, pos, stkt_format("there is no function '%s'", STKT_STR(name)));
        check_rest(cx, args);
        return "error";
    }
        return check_call_def(cx, def, name, pos, target, t, args);
}

int32_t check_find_member(CheckCtx cx, int32_t def, char* name) {
        int32_t i = check_def_first(cx, def);
        int32_t end = STKT_ADD(i, check_def_count(cx, def));
        while ((bool)(i < end)) {
        if ((bool)STKT_EQ(tree_str(cx.mem_names, i), name)) {
        return i;
    }
        i = STKT_ADD(i, 1);
    }
        return 0 - 1;
}

char* check_member(CheckCtx cx, int32_t id) {
        char* name = tree_text(cx, id);
        int32_t pos = tree_pos(cx, id);
        int32_t target = tree_a(cx, id);
        if ((bool)STKT_EQ(tree_kind(cx, target), "name")) {
        char* owner = tree_text(cx, target);
        if ((bool)(check_find_var(cx, owner) < 0)) {
        if (check_is_enum(cx, owner)) {
        if ((bool)(check_find_member(cx, check_find_def(cx, owner, "type"), name) < 0)) {
        check_fail_at(cx, pos, stkt_format("enum '%s' has no '%s'", STKT_STR(owner), STKT_STR(name)));
    }
        check_mark(cx, pos, mark_enum());
        return owner;
    }
        if ((bool)(check_find_def(cx, owner, "alias") >= 0)) {
        check_fail_at(cx, pos, stkt_format("only functions of module '%s' can be used, like %s.%s(...)", STKT_STR(owner), STKT_STR(owner), STKT_STR(name)));
        return "error";
    }
    }
    }
        char* t = check_expr(cx, target);
        if ((bool)STKT_EQ(t, "error")) {
        return "error";
    }
        int32_t def = check_find_def(cx, t, "type");
        char* shown = check_show(t);
        if ((bool)((bool)(def < 0) || (bool)!STKT_EQ(check_def_kind(cx, def), check_def_struct()))) {
        check_fail_at(cx, pos, stkt_format("a value of type %s has no field '%s'", STKT_STR(shown), STKT_STR(name)));
        return "error";
    }
        int32_t member = check_find_member(cx, def, name);
        if ((bool)(member < 0)) {
        check_fail_at(cx, pos, stkt_format("type '%s' has no field '%s'", STKT_STR(t), STKT_STR(name)));
        return "error";
    }
        return tree_str(cx.mem_types, member);
}

char* check_index(CheckCtx cx, int32_t id) {
        int32_t target = tree_a(cx, id);
        char* t = check_expr(cx, target);
        check_whole(cx, tree_b(cx, id), "an index");
        if ((bool)STKT_EQ(t, "error")) {
        return "error";
    }
        if (check_is_str(t)) {
        return "char";
    }
        if (check_starts(t, "array ")) {
        return stkt_str_slice(t, 6, STKT_LEN(t));
    }
        if (check_is_list(t)) {
        check_mark(cx, tree_pos(cx, id), mark_list());
        return stkt_str_slice(t, 1, STKT_LEN(t) - 1);
    }
        char* shown = check_show(t);
        check_fail(cx, target, stkt_format("only lists, arrays and strings have elements but this value is %s", STKT_STR(shown)));
        return "error";
}

bool check_is_zero(CheckCtx cx, int32_t id) {
        char* digits = tree_text(cx, id);
        int32_t i = 0;
        while ((bool)(i < STKT_LEN(digits))) {
        if ((bool)!STKT_EQ(digits[__stkt_at(i, STKT_COUNT(digits), STKT_FILE, 776)], '0')) {
        return ((bool)0);
    }
        i = STKT_ADD(i, 1);
    }
        return (bool)STKT_EQ(tree_kind(cx, id), "int");
}

char* check_binary(CheckCtx cx, int32_t id) {
        char* op = tree_text(cx, id);
        int32_t left = tree_a(cx, id);
        int32_t right = tree_b(cx, id);
        int32_t pos = tree_pos(cx, id);
        char* l = check_expr(cx, left);
        char* r = check_expr(cx, right);
        if ((bool)((bool)STKT_EQ(op, "&&") || (bool)STKT_EQ(op, "||"))) {
        char* shown_side = check_show(l);
        if ((bool)((bool)!STKT_EQ(l, "bool") && (bool)!STKT_EQ(l, "error"))) {
        check_fail(cx, left, stkt_format("'%s' needs bool but this value is %s", STKT_STR(op), STKT_STR(shown_side)));
    }
        shown_side = check_show(r);
        if ((bool)((bool)!STKT_EQ(r, "bool") && (bool)!STKT_EQ(r, "error"))) {
        check_fail(cx, right, stkt_format("'%s' needs bool but this value is %s", STKT_STR(op), STKT_STR(shown_side)));
    }
        return "bool";
    }
        bool compares = (bool)((bool)((bool)((bool)((bool)((bool)STKT_EQ(op, "==") || (bool)STKT_EQ(op, "!=")) || (bool)STKT_EQ(op, "<")) || (bool)STKT_EQ(op, ">")) || (bool)STKT_EQ(op, "<=")) || (bool)STKT_EQ(op, ">="));
        char* result = check_number_pair(cx, l, r);
        char* shown_l = check_show(l);
        char* shown_r = check_show(r);
        if ((bool)STKT_EQ(result, "error")) {
        if (compares) {
        return "bool";
    }
        return "error";
    }
        if ((bool)((bool)STKT_EQ(op, "==") || (bool)STKT_EQ(op, "!="))) {
        bool same = (bool)(((bool)(check_is_str(l) && check_is_str(r))) || ((bool)((bool)STKT_EQ(l, "bool") && (bool)STKT_EQ(r, "bool"))));
        bool mixed = (bool)((bool)((bool)!STKT_EQ(l, r) && check_is_enum(cx, l)) && check_is_enum(cx, r));
        if ((bool)(((bool)(!same)) && ((bool)((bool)STKT_EQ(STKT_LEN(result), 0) || mixed)))) {
        check_fail_at(cx, pos, stkt_format("cannot compare %s with %s", STKT_STR(shown_l), STKT_STR(shown_r)));
    }
        return "bool";
    }
        if ((bool)((bool)((bool)STKT_EQ(op, "+") && check_is_str(l)) && check_is_str(r))) {
        return "str";
    }
        if ((bool)STKT_EQ(STKT_LEN(result), 0)) {
        if (compares) {
        check_fail_at(cx, pos, stkt_format("cannot compare %s with %s", STKT_STR(shown_l), STKT_STR(shown_r)));
        return "bool";
    }
        check_fail_at(cx, pos, stkt_format("'%s' does not work on %s and %s", STKT_STR(op), STKT_STR(shown_l), STKT_STR(shown_r)));
        return "error";
    }
        if (compares) {
        return "bool";
    }
        if ((bool)(((bool)((bool)((bool)((bool)((bool)((bool)STKT_EQ(op, "%") || (bool)STKT_EQ(op, "&")) || (bool)STKT_EQ(op, "|")) || (bool)STKT_EQ(op, "^")) || (bool)STKT_EQ(op, "<<")) || (bool)STKT_EQ(op, ">>"))) && (bool)STKT_EQ(check_int_bits(result), 0))) {
        check_fail_at(cx, pos, stkt_format("'%s' needs whole numbers, not %s and %s", STKT_STR(op), STKT_STR(shown_l), STKT_STR(shown_r)));
        return "error";
    }
        if ((bool)((bool)(((bool)((bool)STKT_EQ(op, "/") || (bool)STKT_EQ(op, "%"))) && (bool)!STKT_EQ(check_int_bits(result), 0)) && check_is_zero(cx, right))) {
        check_fail(cx, right, "division by zero");
    }
        return result;
}

char* check_unary(CheckCtx cx, int32_t id) {
        char* op = tree_text(cx, id);
        int32_t operand = tree_a(cx, id);
        char* t = check_expr(cx, operand);
        char* shown = check_show(t);
        if ((bool)STKT_EQ(t, "error")) {
        return "error";
    }
        if ((bool)STKT_EQ(op, "!")) {
        if ((bool)!STKT_EQ(t, "bool")) {
        check_fail(cx, operand, stkt_format("'!' needs bool but this value is %s", STKT_STR(shown)));
    }
        return "bool";
    }
        if ((bool)((bool)STKT_EQ(t, "char") || check_is_enum(cx, t))) {
        return "i32";
    }
        if ((bool)((bool)STKT_EQ(op, "~") && (bool)STKT_EQ(check_int_bits(t), 0))) {
        check_fail(cx, operand, stkt_format("'~' needs a whole number but this value is %s", STKT_STR(shown)));
        return "error";
    }
        if ((bool)((bool)STKT_EQ(op, "-") && ((bool)(!check_is_number(t))))) {
        check_fail(cx, operand, stkt_format("'-' needs a number but this value is %s", STKT_STR(shown)));
        return "error";
    }
        return t;
}

char* check_cast(CheckCtx cx, int32_t id) {
        char* want = check_type(cx, tree_a(cx, id));
        char* t = check_expr(cx, tree_b(cx, id));
        if ((bool)((bool)((bool)STKT_EQ(want, "error") || (bool)STKT_EQ(t, "error")) || (bool)STKT_EQ(want, t))) {
        return want;
    }
        bool from_ok = (bool)((bool)((bool)(check_is_number(t) || (bool)STKT_EQ(t, "char")) || (bool)STKT_EQ(t, "bool")) || check_is_enum(cx, t));
        bool to_ok = (bool)((bool)(check_is_number(want) || (bool)STKT_EQ(want, "char")) || (bool)STKT_EQ(want, "bool"));
        char* shown = check_show(t);
        if ((bool)(((bool)(((bool)(!from_ok)) || ((bool)(!to_ok)))) && ((bool)(!((bool)(check_is_str(want) && check_is_str(t))))))) {
        check_fail(cx, tree_b(cx, id), stkt_format("cannot convert %s to %s", STKT_STR(shown), STKT_STR(want)));
    }
        return want;
}

char* check_ternary(CheckCtx cx, int32_t id) {
        check_cond(cx, tree_a(cx, id));
        char* l = check_expr(cx, tree_b(cx, id));
        char* r = check_expr(cx, tree_c(cx, id));
        if ((bool)((bool)STKT_EQ(l, r) || (bool)STKT_EQ(r, "error"))) {
        return l;
    }
        if ((bool)STKT_EQ(l, "error")) {
        return r;
    }
        if ((bool)(check_is_str(l) && check_is_str(r))) {
        return "str";
    }
        char* both = check_number_pair(cx, l, r);
        char* shown_l = check_show(l);
        char* shown_r = check_show(r);
        if ((bool)STKT_EQ(STKT_LEN(both), 0)) {
        check_fail(cx, tree_c(cx, id), stkt_format("both results must have the same type but these are %s and %s", STKT_STR(shown_l), STKT_STR(shown_r)));
        return "error";
    }
        return both;
}

bool check_has_break(CheckCtx cx, int32_t first) {
        int32_t stmt = first;
        while ((bool)!STKT_EQ(stmt, 0)) {
        char* kind = tree_kind(cx, stmt);
        if ((bool)STKT_EQ(kind, "break")) {
        return ((bool)1);
    }
        if ((bool)((bool)STKT_EQ(kind, "block") && check_has_break(cx, tree_a(cx, stmt)))) {
        return ((bool)1);
    }
        if ((bool)STKT_EQ(kind, "if")) {
        if (check_has_break(cx, tree_a(cx, tree_b(cx, stmt)))) {
        return ((bool)1);
    }
        int32_t other = tree_c(cx, stmt);
        if ((bool)((bool)((bool)!STKT_EQ(other, 0) && (bool)STKT_EQ(tree_kind(cx, other), "block")) && check_has_break(cx, tree_a(cx, other)))) {
        return ((bool)1);
    }
        if ((bool)((bool)((bool)!STKT_EQ(other, 0) && (bool)STKT_EQ(tree_kind(cx, other), "if")) && check_has_break(cx, other))) {
        return ((bool)1);
    }
    }
        stmt = tree_next(cx, stmt);
    }
        return ((bool)0);
}

bool check_is_complete(CheckCtx cx, int32_t id) {
        int32_t cases = 0;
        int32_t needed = 0 - 1;
        int32_t branch = tree_b(cx, id);
        while ((bool)!STKT_EQ(branch, 0)) {
        int32_t target = tree_a(cx, branch);
        if ((bool)STKT_EQ(target, 0)) {
        return ((bool)1);
    }
        cases = STKT_ADD(cases, 1);
        if ((bool)STKT_EQ(tree_kind(cx, target), "bool")) {
        needed = 2;
    }
        if ((bool)STKT_EQ(tree_kind(cx, target), "member")) {
        int32_t def = check_find_def(cx, tree_text(cx, tree_a(cx, target)), "type");
        if ((bool)(def >= 0)) {
        needed = check_def_count(cx, def);
    }
    }
        branch = tree_next(cx, branch);
    }
        return (bool)STKT_EQ(cases, needed);
}

bool check_ends(CheckCtx cx, int32_t first) {
        int32_t stmt = first;
        while ((bool)!STKT_EQ(stmt, 0)) {
        char* kind = tree_kind(cx, stmt);
        int32_t a = tree_a(cx, stmt);
        if ((bool)STKT_EQ(kind, "return")) {
        return ((bool)1);
    }
        if ((bool)((bool)((bool)STKT_EQ(kind, "expr") && (bool)STKT_EQ(tree_kind(cx, a), "call")) && (bool)STKT_EQ(tree_text(cx, a), "stkt_exit"))) {
        return ((bool)1);
    }
        if ((bool)((bool)((bool)STKT_EQ(kind, "while") && (bool)STKT_EQ(tree_kind(cx, a), "bool")) && (bool)STKT_EQ(tree_text(cx, a), "true"))) {
        if (((bool)(!check_has_break(cx, tree_a(cx, tree_b(cx, stmt)))))) {
        return ((bool)1);
    }
    }
        if ((bool)((bool)((bool)STKT_EQ(kind, "if") && (bool)!STKT_EQ(tree_c(cx, stmt), 0)) && check_ends(cx, tree_a(cx, tree_b(cx, stmt))))) {
        int32_t other = tree_c(cx, stmt);
        if ((bool)STKT_EQ(tree_kind(cx, other), "block")) {
        other = tree_a(cx, other);
    }
        if (check_ends(cx, other)) {
        return ((bool)1);
    }
    }
        if ((bool)((bool)STKT_EQ(kind, "match") && check_is_complete(cx, stmt))) {
        bool all_end = ((bool)1);
        int32_t branch = tree_b(cx, stmt);
        while ((bool)!STKT_EQ(branch, 0)) {
        int32_t body = tree_a(cx, tree_b(cx, branch));
        if ((bool)(((bool)(!check_ends(cx, body))) || check_has_break(cx, body))) {
        all_end = ((bool)0);
    }
        branch = tree_next(cx, branch);
    }
        if (all_end) {
        return ((bool)1);
    }
    }
        stmt = tree_next(cx, stmt);
    }
        return ((bool)0);
}

void check_body(CheckCtx cx, int32_t params, char* ret_type, int32_t body) {
        int32_t defs = check_enter(cx);
        int32_t old_floor = tree_get(cx.state, state_floor());
        int32_t old_block = tree_get(cx.state, state_block());
        int32_t old_loops = tree_get(cx.state, state_loops());
        int32_t start = tree_count(cx.var_names);
        tree_set(cx.state, state_floor(), start);
        tree_set(cx.state, state_block(), start);
        tree_set(cx.state, state_loops(), 0);
        tree_push_str(cx.var_names, "return");
        tree_push_str(cx.var_types, ret_type);
        tree_push(cx.var_info, 0);
        int32_t param = params;
        while ((bool)!STKT_EQ(param, 0)) {
        check_declare(cx, tree_pos(cx, param), tree_text(cx, param), check_type(cx, tree_a(cx, param)), 0);
        param = tree_next(cx, param);
    }
        check_stmts(cx, tree_a(cx, body));
        check_close(cx, start);
        tree_set(cx.state, state_floor(), old_floor);
        tree_set(cx.state, state_block(), old_block);
        tree_set(cx.state, state_loops(), old_loops);
        check_leave(cx, defs);
}

char* check_ret_type(CheckCtx cx, int32_t id) {
        if ((bool)STKT_EQ(tree_text(cx, id), "void")) {
        return "void";
    }
        return check_type(cx, id);
}

char* check_lambda(CheckCtx cx, int32_t id) {
        char* ret_type = check_ret_type(cx, tree_b(cx, id));
        check_body(cx, tree_a(cx, id), ret_type, tree_c(cx, id));
        if ((bool)((bool)((bool)!STKT_EQ(ret_type, "void") && (bool)!STKT_EQ(ret_type, "error")) && ((bool)(!check_ends(cx, tree_a(cx, tree_c(cx, id))))))) {
        check_fail(cx, id, stkt_format("this lambda can end without returning a value, it must always return %s", STKT_STR(ret_type)));
    }
        char* params = "";
        int32_t param = tree_a(cx, id);
        while ((bool)!STKT_EQ(param, 0)) {
        if ((bool)(STKT_LEN(params) > 0)) {
        params = STKT_ADD(params, ", ");
    }
        char* param_type = tree_text(cx, tree_a(cx, param));
        params = STKT_ADD(params, param_type);
        param = tree_next(cx, param);
    }
        return STKT_ADD(STKT_ADD(STKT_ADD("fn(", params), ") -> "), ret_type);
}

char* check_expr(CheckCtx cx, int32_t id) {
        char* kind = tree_kind(cx, id);
        int32_t a = tree_a(cx, id);
        if ((bool)STKT_EQ(kind, "name")) {
        char* name = tree_text(cx, id);
        int32_t v = check_find_var(cx, name);
        if ((bool)(v >= 0)) {
        return tree_str(cx.var_types, v);
    }
        int32_t def = check_find_fn(cx, name);
        if ((bool)(def >= 0)) {
        return check_fn_type(cx, def);
    }
        check_unknown(cx, id, name);
        return "error";
    }
        if ((bool)STKT_EQ(kind, "int")) {
        return "#int";
    }
        if ((bool)STKT_EQ(kind, "float")) {
        return "#float";
    }
        if ((bool)STKT_EQ(kind, "str")) {
        return "str";
    }
        if ((bool)STKT_EQ(kind, "char")) {
        return "char";
    }
        if ((bool)STKT_EQ(kind, "bool")) {
        return "bool";
    }
        if ((bool)STKT_EQ(kind, "binary")) {
        return check_binary(cx, id);
    }
        if ((bool)STKT_EQ(kind, "call")) {
        return check_call(cx, id);
    }
        if ((bool)STKT_EQ(kind, "member")) {
        return check_member(cx, id);
    }
        if ((bool)STKT_EQ(kind, "method")) {
        return check_method(cx, id);
    }
        if ((bool)STKT_EQ(kind, "index")) {
        return check_index(cx, id);
    }
        if ((bool)STKT_EQ(kind, "unary")) {
        return check_unary(cx, id);
    }
        if ((bool)STKT_EQ(kind, "cast")) {
        return check_cast(cx, id);
    }
        if ((bool)STKT_EQ(kind, "ternary")) {
        return check_ternary(cx, id);
    }
        if ((bool)STKT_EQ(kind, "lambda")) {
        return check_lambda(cx, id);
    }
        if ((bool)STKT_EQ(kind, "interp")) {
        int32_t part = a;
        while ((bool)!STKT_EQ(part, 0)) {
        check_printable(cx, part);
        part = tree_next(cx, part);
    }
        return "str";
    }
        if ((bool)STKT_EQ(kind, "range")) {
        check_want(cx, "str", a, "the text before [..]");
        check_whole(cx, tree_b(cx, id), "the start");
        check_whole(cx, tree_c(cx, id), "the end");
        return "str";
    }
        if ((bool)STKT_EQ(kind, "len")) {
        char* measured = check_expr(cx, a);
        char* shown_len = check_show(measured);
        if ((bool)((bool)(((bool)(!check_is_str(measured))) && ((bool)(!check_is_list(measured)))) && (bool)!STKT_EQ(measured, "error"))) {
        check_fail(cx, a, stkt_format("len() needs a list or a string but this value is %s", STKT_STR(shown_len)));
    }
        return "i32";
    }
        if ((bool)STKT_EQ(kind, "pop")) {
        char* popped = check_expr(cx, a);
        char* shown_pop = check_show(popped);
        if (check_is_list(popped)) {
        return stkt_str_slice(popped, 1, STKT_LEN(popped) - 1);
    }
        if ((bool)!STKT_EQ(popped, "error")) {
        check_fail(cx, a, stkt_format("pop() needs a list but this value is %s", STKT_STR(shown_pop)));
    }
        return "error";
    }
        if ((bool)STKT_EQ(kind, "isok")) {
        char* asserted = check_expr(cx, a);
        check_want(cx, "str", tree_b(cx, id), "the message");
        if ((bool)STKT_EQ(asserted, "void")) {
        check_fail(cx, a, "this gives no value to check");
        return "error";
    }
        return asserted;
    }
        if ((bool)STKT_EQ(kind, "or")) {
        char* tried = check_expr(cx, a);
        if ((bool)STKT_EQ(tried, "void")) {
        check_fail(cx, a, "this gives no value to replace");
        tried = "error";
    }
        check_want(cx, tried, tree_b(cx, id), "the fallback");
        return tried;
    }
        if ((bool)STKT_EQ(kind, "scan")) {
        if ((bool)!STKT_EQ(tree_b(cx, id), 0)) {
        check_want(cx, "str", tree_b(cx, id), "the prompt");
    }
        char* wanted = check_type(cx, a);
        if ((bool)((bool)!STKT_EQ(wanted, "error") && ((bool)(!is_primitive_type(wanted))))) {
        check_fail(cx, a, stkt_format("a value of type %s cannot be typed in", STKT_STR(wanted)));
    }
        return wanted;
    }
        if ((bool)STKT_EQ(kind, "list")) {
        char* first_type = "";
        int32_t elem = a;
        while ((bool)!STKT_EQ(elem, 0)) {
        first_type = check_expr(cx, elem);
        elem = tree_next(cx, elem);
    }
        check_fail(cx, id, "a list can only be written in a 'let' with its type yet, store it in a variable first");
        return "error";
    }
        check_fail(cx, id, "a map can only be written in a 'let' with its type yet");
        return "error";
}

void check_close(CheckCtx cx, int32_t start) {
        tree_cut_str(cx.var_names, start);
        tree_cut_str(cx.var_types, start);
        tree_cut(cx.var_info, start);
}

int32_t check_enter(CheckCtx cx) {
        tree_set(cx.state, state_depth(), STKT_ADD(tree_get(cx.state, state_depth()), 1));
        return tree_count(cx.def_names);
}

void check_leave(CheckCtx cx, int32_t defs) {
        tree_set(cx.state, state_depth(), tree_get(cx.state, state_depth()) - 1);
        int32_t i = defs;
        while ((bool)(i < tree_count(cx.def_names))) {
        tree_set_str(cx.def_names, i, "");
        i = STKT_ADD(i, 1);
    }
}

void check_block(CheckCtx cx, int32_t block) {
        int32_t defs = check_enter(cx);
        int32_t old_block = tree_get(cx.state, state_block());
        int32_t start = tree_count(cx.var_names);
        tree_set(cx.state, state_block(), start);
        check_stmts(cx, tree_a(cx, block));
        check_close(cx, start);
        tree_set(cx.state, state_block(), old_block);
        check_leave(cx, defs);
}

void check_loop_body(CheckCtx cx, int32_t block) {
        int32_t loops = tree_get(cx.state, state_loops());
        tree_set(cx.state, state_loops(), STKT_ADD(loops, 1));
        check_block(cx, block);
        tree_set(cx.state, state_loops(), loops);
}

int32_t check_text_size(char* text) {
        int32_t size = 0;
        int32_t i = 1;
        while ((bool)(i < STKT_LEN(text) - 1)) {
        if ((bool)STKT_EQ(text[__stkt_at(i, STKT_COUNT(text), STKT_FILE, 1219)], '\\')) {
        i = STKT_ADD(i, 1);
    }
        i = STKT_ADD(i, 1);
        size = STKT_ADD(size, 1);
    }
        return size;
}

void check_let(CheckCtx cx, int32_t id) {
        char* name = tree_text(cx, id);
        int32_t pos = tree_pos(cx, id);
        int32_t value = tree_b(cx, id);
        if ((bool)STKT_EQ(tree_a(cx, id), 0)) {
        if ((bool)((bool)STKT_EQ(tree_kind(cx, value), "list") || (bool)STKT_EQ(tree_kind(cx, value), "map"))) {
        check_fail_at(cx, pos, stkt_format("'%s' needs a type here, like let %s: [i32] = []", STKT_STR(name), STKT_STR(name)));
        check_declare(cx, pos, name, "error", 0);
        return;
    }
        char* inferred = check_expr(cx, value);
        if ((bool)STKT_EQ(inferred, "void")) {
        check_fail(cx, value, stkt_format("this gives no value to store in '%s'", STKT_STR(name)));
        inferred = "error";
    }
        if ((bool)STKT_EQ(inferred, "#int")) {
        check_match(cx, "i32", inferred, value, stkt_format("'%s'", STKT_STR(name)));
        inferred = "i32";
    }
        if ((bool)STKT_EQ(inferred, "#float")) {
        inferred = "f32";
    }
        check_declare(cx, pos, name, inferred, 0);
        return;
    }
        char* t = check_type(cx, tree_a(cx, id));
        if ((bool)!STKT_EQ(value, 0)) {
        char* kind = tree_kind(cx, value);
        if ((bool)((bool)STKT_EQ(kind, "list") && check_is_list(t))) {
        check_elems(cx, stkt_str_slice(t, 1, STKT_LEN(t) - 1), tree_a(cx, value));
    }
        if ((bool)((bool)((bool)STKT_EQ(kind, "map") && ((bool)(!check_is_map(t)))) && (bool)!STKT_EQ(t, "error"))) {
        check_fail(cx, value, stkt_format("'%s' is %s but this value is an empty map", STKT_STR(name), STKT_STR(t)));
    }
        if (check_starts(t, "str[")) {
        if ((bool)!STKT_EQ(kind, "str")) {
        check_fail(cx, value, stkt_format("only a plain string can fill a %s yet", STKT_STR(t)));
    } else {
        int32_t size = check_text_size(tree_text(cx, value));
        char* room = stkt_str_slice(t, 4, STKT_LEN(t) - 1);
        if (((bool)(!check_int_fits_count(size, room)))) {
        check_fail(cx, value, stkt_format("this text has %s characters but '%s' is %s", STKT_STR(size), STKT_STR(name), STKT_STR(t)));
    }
    }
    }
        if ((bool)((bool)STKT_EQ(kind, "list") && (bool)STKT_EQ(t, "error"))) {
        check_rest(cx, tree_a(cx, value));
    }
        if ((bool)((bool)(((bool)(!((bool)((bool)STKT_EQ(kind, "list") && ((bool)(check_is_list(t) || (bool)STKT_EQ(t, "error"))))))) && (bool)!STKT_EQ(kind, "map")) && ((bool)(!check_starts(t, "str["))))) {
        check_want(cx, t, value, stkt_format("'%s'", STKT_STR(name)));
    }
    }
        check_declare(cx, pos, name, t, 0);
}

bool check_int_fits_count(int32_t size, char* room) {
        int32_t limit = 0;
        int32_t i = 0;
        while ((bool)((bool)(i < STKT_LEN(room)) && (bool)(limit < 100000000))) {
        limit = STKT_ADD(limit * 10, (room[__stkt_at(i, STKT_COUNT(room), STKT_FILE, 1290)] - '0'));
        i = STKT_ADD(i, 1);
    }
        return (bool)(size <= limit);
}

void check_array(CheckCtx cx, int32_t id) {
        char* t = check_type(cx, tree_a(cx, id));
        int32_t size = tree_b(cx, id);
        int32_t elems = tree_c(cx, id);
        char* name = tree_text(cx, id);
        check_whole(cx, size, "the size");
        if ((bool)(check_is_fixed_int(cx, size) && (bool)(check_fixed_value(cx, size) < 0))) {
        int32_t shown_size = check_fixed_value(cx, size);
        check_fail(cx, size, stkt_format("an array cannot have size %s", STKT_STR(shown_size)));
    }
        if ((bool)!STKT_EQ(elems, 0)) {
        if ((bool)!STKT_EQ(tree_kind(cx, elems), "list")) {
        check_fail(cx, elems, "an array can only be filled with a list like [1, 2] yet");
    } else {
        check_elems(cx, t, tree_a(cx, elems));
        if (((bool)(!check_is_fixed_int(cx, size)))) {
        check_fail(cx, size, "an array that is filled with a list needs a number as its size");
    }
        int32_t count = 0;
        int32_t elem = tree_a(cx, elems);
        while ((bool)!STKT_EQ(elem, 0)) {
        count = STKT_ADD(count, 1);
        elem = tree_next(cx, elem);
    }
        char* room = tree_text(cx, size);
        if ((bool)((bool)STKT_EQ(tree_kind(cx, size), "int") && ((bool)(!check_int_fits_count(count, room))))) {
        check_fail(cx, elems, stkt_format("'%s' has room for %s but this list has %s", STKT_STR(name), STKT_STR(room), STKT_STR(count)));
    }
    }
    }
        if ((bool)!STKT_EQ(t, "error")) {
        t = STKT_ADD("array ", t);
    }
        check_declare(cx, tree_pos(cx, id), name, t, 0);
}

void check_assign(CheckCtx cx, int32_t id) {
        int32_t target = tree_a(cx, id);
        int32_t value = tree_b(cx, id);
        char* kind = tree_kind(cx, target);
        int32_t root = target;
        while ((bool)((bool)STKT_EQ(tree_kind(cx, root), "member") || (bool)STKT_EQ(tree_kind(cx, root), "index"))) {
        root = tree_a(cx, root);
    }
        if ((bool)!STKT_EQ(tree_kind(cx, root), "name")) {
        check_fail(cx, target, "only a variable, a field or an element can be assigned to");
        char* unused = check_expr(cx, value);
        return;
    }
        char* t = check_expr(cx, target);
        char* name = tree_text(cx, root);
        int32_t v = check_find_var(cx, name);
        if ((bool)((bool)(v < 0) && (bool)!STKT_EQ(t, "error"))) {
        check_fail(cx, target, stkt_format("'%s' cannot be assigned to", STKT_STR(name)));
        t = "error";
    }
        if ((bool)((bool)(v >= 0) && (bool)STKT_EQ(tree_get(cx.var_info, v), 1))) {
        check_fail(cx, target, stkt_format("'%s' is const and cannot change", STKT_STR(name)));
    }
        char* shown = check_show(t);
        if ((bool)(check_starts(t, "str[") || check_starts(t, "array "))) {
        check_fail(cx, target, stkt_format("replacing all of %s is not supported yet, change its elements instead", STKT_STR(shown)));
        t = "error";
    }
        char* what = stkt_format("'%s'", STKT_STR(name));
        if ((bool)STKT_EQ(kind, "member")) {
        char* field = tree_text(cx, target);
        what = stkt_format("'%s'", STKT_STR(field));
    }
        if ((bool)STKT_EQ(kind, "index")) {
        what = "an element";
    }
        check_want(cx, t, value, what);
}

bool check_is_fixed_int(CheckCtx cx, int32_t id) {
        char* kind = tree_kind(cx, id);
        char* op = tree_text(cx, id);
        if ((bool)STKT_EQ(kind, "unary")) {
        return (bool)((bool)!STKT_EQ(op, "!") && check_is_fixed_int(cx, tree_a(cx, id)));
    }
        if ((bool)((bool)((bool)STKT_EQ(kind, "binary") && ((bool)((bool)STKT_EQ(op, "/") || (bool)STKT_EQ(op, "%")))) && (bool)!STKT_EQ(tree_kind(cx, tree_b(cx, id)), "int"))) {
        return ((bool)0);
    }
        if ((bool)((bool)((bool)STKT_EQ(kind, "binary") && (bool)!STKT_EQ(op, "==")) && (bool)!STKT_EQ(op, "!="))) {
        return (bool)(check_is_fixed_int(cx, tree_a(cx, id)) && check_is_fixed_int(cx, tree_b(cx, id)));
    }
        return (bool)STKT_EQ(kind, "int");
}

int32_t check_fixed_value(CheckCtx cx, int32_t id) {
        char* text = tree_text(cx, id);
        int32_t value = 0;
        if ((bool)STKT_EQ(tree_kind(cx, id), "int")) {
        int32_t i = 0;
        while ((bool)((bool)(i < STKT_LEN(text)) && (bool)(value < 100000000))) {
        value = STKT_ADD(value * 10, (text[__stkt_at(i, STKT_COUNT(text), STKT_FILE, 1397)] - '0'));
        i = STKT_ADD(i, 1);
    }
        return value;
    }
        int32_t l = check_fixed_value(cx, tree_a(cx, id));
        if ((bool)STKT_EQ(tree_kind(cx, id), "unary")) {
        if ((bool)STKT_EQ(text, "~")) {
        return (~l);
    }
        return 0 - l;
    }
        int32_t r = check_fixed_value(cx, tree_b(cx, id));
        if ((bool)STKT_EQ(text, "+")) {
        return STKT_ADD(l, r);
    }
        if ((bool)STKT_EQ(text, "-")) {
        return l - r;
    }
        if ((bool)STKT_EQ(text, "*")) {
        return l * r;
    }
        if ((bool)(((bool)((bool)STKT_EQ(text, "/") || (bool)STKT_EQ(text, "%"))) && (bool)STKT_EQ(r, 0))) {
        return 0;
    }
        if ((bool)STKT_EQ(text, "/")) {
        return STKT_DIV(l, /, r, 1414);
    }
        if ((bool)STKT_EQ(text, "%")) {
        return STKT_DIV(l, %, r, 1415);
    }
        if ((bool)STKT_EQ(text, "&")) {
        return (l) & (r);
    }
        if ((bool)STKT_EQ(text, "|")) {
        return (l) | (r);
    }
        if ((bool)STKT_EQ(text, "^")) {
        return (l) ^ (r);
    }
        return 0;
}

bool check_is_fixed(CheckCtx cx, int32_t id) {
        char* kind = tree_kind(cx, id);
        if ((bool)((bool)((bool)((bool)STKT_EQ(kind, "int") || (bool)STKT_EQ(kind, "char")) || (bool)STKT_EQ(kind, "bool")) || (bool)STKT_EQ(kind, "str"))) {
        return ((bool)1);
    }
        if ((bool)STKT_EQ(kind, "unary")) {
        return check_is_fixed(cx, tree_a(cx, id));
    }
        if ((bool)STKT_EQ(kind, "binary")) {
        return check_is_fixed_int(cx, id);
    }
        return (bool)((bool)((bool)STKT_EQ(kind, "member") && (bool)STKT_EQ(tree_kind(cx, tree_a(cx, id)), "name")) && check_is_enum(cx, tree_text(cx, tree_a(cx, id))));
}

void check_match_stmt(CheckCtx cx, int32_t id) {
        char* t = check_expr(cx, tree_a(cx, id));
        char* shown = check_show(t);
        if ((bool)((bool)((bool)((bool)((bool)STKT_EQ(check_int_bits(t), 0) && (bool)!STKT_EQ(t, "char")) && (bool)!STKT_EQ(t, "bool")) && (bool)!STKT_EQ(t, "error")) && ((bool)(!check_is_enum(cx, t))))) {
        check_fail(cx, tree_a(cx, id), stkt_format("match on %s is not supported yet, use if and else", STKT_STR(shown)));
        t = "error";
    }
        if ((bool)STKT_EQ(t, "#int")) {
        t = "i32";
    }
        bool has_default = ((bool)0);
        int32_t branch = tree_b(cx, id);
        while ((bool)!STKT_EQ(branch, 0)) {
        int32_t target = tree_a(cx, branch);
        if ((bool)STKT_EQ(target, 0)) {
        if (has_default) {
        check_fail(cx, branch, "this match already has a default case");
    }
        has_default = ((bool)1);
    } else {
        char* got = check_expr(cx, target);
        if ((bool)STKT_EQ(t, "error")) {
        got = "error";
    }
        if (((bool)(!((bool)(check_is_enum(cx, t) && (bool)!STKT_EQ(check_int_bits(got), 0)))))) {
        check_match(cx, t, got, target, "the matched value");
    }
        if ((bool)((bool)!STKT_EQ(got, "error") && ((bool)(!check_is_fixed(cx, target))))) {
        check_fail(cx, target, "a case must be a fixed value, not a variable or a calculation");
    }
        int32_t earlier = tree_b(cx, id);
        while ((bool)!STKT_EQ(earlier, branch)) {
        int32_t other = tree_a(cx, earlier);
        char* target_kind = tree_kind(cx, target);
        char* target_text = tree_text(cx, target);
        if ((bool)((bool)((bool)((bool)!STKT_EQ(other, 0) && (bool)STKT_EQ(tree_kind(cx, other), target_kind)) && (bool)!STKT_EQ(target_kind, "unary")) && (bool)STKT_EQ(tree_text(cx, other), target_text))) {
        check_fail(cx, target, "this case is already there");
        break;
    }
        earlier = tree_next(cx, earlier);
    }
    }
        check_block(cx, tree_b(cx, branch));
        branch = tree_next(cx, branch);
    }
}

void check_return(CheckCtx cx, int32_t id) {
        int32_t value = tree_a(cx, id);
        int32_t v = check_find_var(cx, "return");
        if ((bool)(v < 0)) {
        check_fail(cx, id, "'return' only works in a function");
        if ((bool)!STKT_EQ(value, 0)) {
        char* unused = check_expr(cx, value);
    }
        return;
    }
        char* want = tree_str(cx.var_types, v);
        if ((bool)STKT_EQ(value, 0)) {
        if ((bool)((bool)!STKT_EQ(want, "void") && (bool)!STKT_EQ(want, "error"))) {
        check_fail(cx, id, stkt_format("this function returns %s, add a value", STKT_STR(want)));
    }
        return;
    }
        if ((bool)STKT_EQ(want, "void")) {
        char* given = check_expr(cx, value);
        if ((bool)!STKT_EQ(given, "error")) {
        check_fail(cx, value, "this function returns nothing, so 'return' takes no value");
    }
        return;
    }
        check_want(cx, want, value, "the result");
}

void check_forin(CheckCtx cx, int32_t id) {
        int32_t defs = check_enter(cx);
        int32_t coll = tree_a(cx, id);
        char* t = check_expr(cx, coll);
        char* elem = "error";
        char* shown = check_show(t);
        if (check_is_list(t)) {
        elem = stkt_str_slice(t, 1, STKT_LEN(t) - 1);
    }
        if (check_is_map(t)) {
        if ((bool)STKT_EQ(check_map_value(t), "str")) {
        check_mark(cx, tree_pos(cx, id), mark_map_str());
    } else {
        check_mark(cx, tree_pos(cx, id), mark_map_i32());
    }
        elem = "str";
    }
        if ((bool)((bool)STKT_EQ(elem, "error") && (bool)!STKT_EQ(t, "error"))) {
        check_fail(cx, coll, stkt_format("only lists and maps can be looped over but this value is %s", STKT_STR(shown)));
    }
        int32_t old_block = tree_get(cx.state, state_block());
        int32_t loops = tree_get(cx.state, state_loops());
        int32_t start = tree_count(cx.var_names);
        tree_set(cx.state, state_block(), start);
        tree_set(cx.state, state_loops(), STKT_ADD(loops, 1));
        check_declare(cx, tree_pos(cx, id), tree_text(cx, id), elem, 0);
        check_stmts(cx, tree_a(cx, tree_b(cx, id)));
        check_close(cx, start);
        tree_set(cx.state, state_block(), old_block);
        tree_set(cx.state, state_loops(), loops);
        check_leave(cx, defs);
}

void check_for(CheckCtx cx, int32_t id) {
        int32_t old_block = tree_get(cx.state, state_block());
        int32_t start = tree_count(cx.var_names);
        tree_set(cx.state, state_block(), start);
        check_stmt(cx, tree_a(cx, id));
        int32_t cond = tree_b(cx, id);
        check_cond(cx, cond);
        check_stmt(cx, tree_next(cx, cond));
        check_loop_body(cx, tree_c(cx, id));
        check_close(cx, start);
        tree_set(cx.state, state_block(), old_block);
}

void check_stmts(CheckCtx cx, int32_t first) {
        int32_t stmt = first;
        while ((bool)!STKT_EQ(stmt, 0)) {
        check_stmt(cx, stmt);
        stmt = tree_next(cx, stmt);
    }
}

void check_stmt(CheckCtx cx, int32_t id) {
        char* kind = tree_kind(cx, id);
        int32_t a = tree_a(cx, id);
        int32_t b = tree_b(cx, id);
        int32_t c = tree_c(cx, id);
        if ((bool)STKT_EQ(kind, "let")) {
        check_let(cx, id);
    }
        if ((bool)STKT_EQ(kind, "array")) {
        check_array(cx, id);
    }
        if ((bool)STKT_EQ(kind, "assign")) {
        check_assign(cx, id);
    }
        if ((bool)STKT_EQ(kind, "onscreen")) {
        check_printable(cx, a);
    }
        if ((bool)STKT_EQ(kind, "return")) {
        check_return(cx, id);
    }
        if ((bool)STKT_EQ(kind, "match")) {
        check_match_stmt(cx, id);
    }
        if ((bool)STKT_EQ(kind, "forin")) {
        check_forin(cx, id);
    }
        if ((bool)STKT_EQ(kind, "for")) {
        check_for(cx, id);
    }
        if ((bool)STKT_EQ(kind, "block")) {
        check_block(cx, id);
    }
        if ((bool)STKT_EQ(kind, "expr")) {
        char* unused = check_expr(cx, a);
    }
        if ((bool)STKT_EQ(kind, "const")) {
        char* name = tree_text(cx, id);
        char* t = check_type(cx, a);
        check_want(cx, t, b, stkt_format("'%s'", STKT_STR(name)));
        check_declare(cx, tree_pos(cx, id), name, t, 1);
    }
        if ((bool)STKT_EQ(kind, "append")) {
        char* list_type = check_expr(cx, a);
        char* shown = check_show(list_type);
        if (check_is_list(list_type)) {
        check_want(cx, stkt_str_slice(list_type, 1, STKT_LEN(list_type) - 1), b, "an element");
    } else {
        char* added = check_expr(cx, b);
        if ((bool)!STKT_EQ(list_type, "error")) {
        check_fail(cx, a, stkt_format("append() needs a list but this value is %s", STKT_STR(shown)));
    }
    }
    }
        if ((bool)STKT_EQ(kind, "if")) {
        check_cond(cx, a);
        check_block(cx, b);
        if ((bool)!STKT_EQ(c, 0)) {
        check_stmt(cx, c);
    }
    }
        if ((bool)STKT_EQ(kind, "while")) {
        check_cond(cx, a);
        check_loop_body(cx, b);
    }
        if ((bool)STKT_EQ(kind, "loop")) {
        check_whole(cx, a, "the number of rounds");
        if ((bool)!STKT_EQ(b, 0)) {
        check_whole(cx, b, "the step");
    }
        check_loop_body(cx, c);
    }
        if ((bool)(((bool)((bool)STKT_EQ(kind, "break") || (bool)STKT_EQ(kind, "continue"))) && (bool)STKT_EQ(tree_get(cx.state, state_loops()), 0))) {
        check_fail(cx, id, stkt_format("'%s' only works in a loop", STKT_STR(kind)));
    }
        if ((bool)((bool)STKT_EQ(kind, "struct") || (bool)STKT_EQ(kind, "enum"))) {
        if ((bool)(tree_get(cx.state, state_depth()) > 0)) {
        check_collect_type(cx, id);
    }
        check_members(cx, id);
    }
        if ((bool)STKT_EQ(kind, "fn")) {
        char* ret_type = check_ret_type(cx, b);
        check_body(cx, a, ret_type, c);
        if ((bool)((bool)((bool)!STKT_EQ(ret_type, "void") && (bool)!STKT_EQ(ret_type, "error")) && ((bool)(!check_ends(cx, tree_a(cx, c)))))) {
        char* fn_name = tree_text(cx, id);
        check_fail(cx, id, stkt_format("%s() can end without returning a value, it must always return %s", STKT_STR(fn_name), STKT_STR(ret_type)));
    }
    }
        if ((bool)((bool)STKT_EQ(kind, "export") && (bool)!STKT_EQ(a, 0))) {
        check_stmt(cx, a);
    }
        if ((bool)((bool)STKT_EQ(kind, "export") && (bool)STKT_EQ(a, 0))) {
        char* exported = tree_text(cx, id);
        if ((bool)((bool)((bool)(check_find_fn(cx, exported) < 0) && (bool)(check_find_def(cx, exported, "type") < 0)) && (bool)(check_find_var(cx, exported) < 0))) {
        check_unknown(cx, id, exported);
    }
    }
}

void check_add_def(CheckCtx cx, int32_t pos, char* name, char* t, int32_t kind, int32_t first) {
        bool is_fn = (bool)((bool)STKT_EQ(kind, check_def_fn()) || (bool)STKT_EQ(kind, check_def_private()));
        if ((bool)(((bool)(is_fn && (bool)(check_find_def(cx, name, "fn") >= 0))) || ((bool)((bool)!STKT_EQ(kind, check_def_alias()) && (bool)(check_find_def(cx, name, "type") >= 0))))) {
        check_fail_at(cx, pos, stkt_format("'%s' is already defined", STKT_STR(name)));
    }
        tree_push_str(cx.def_names, name);
        tree_push_str(cx.def_types, t);
        tree_push(cx.def_info, kind);
        tree_push(cx.def_info, first);
        tree_push(cx.def_info, tree_count(cx.mem_names) - first);
        tree_push(cx.def_info, tree_get(cx.state, state_file()));
}

void check_add_member(CheckCtx cx, char* name, char* t) {
        tree_push_str(cx.mem_names, name);
        tree_push_str(cx.mem_types, t);
}

void check_collect_type(CheckCtx cx, int32_t id) {
        char* name = tree_text(cx, id);
        int32_t pos = tree_pos(cx, id);
        int32_t first = tree_count(cx.mem_names);
        int32_t kind = check_def_enum();
        int32_t item = tree_a(cx, id);
        check_name(cx, pos, name);
        if ((bool)(is_primitive_type(name) || (bool)STKT_EQ(name, "void"))) {
        check_fail_at(cx, pos, stkt_format("'%s' is reserved, use another name", STKT_STR(name)));
    }
        if ((bool)STKT_EQ(tree_kind(cx, id), "struct")) {
        kind = check_def_struct();
    }
        while ((bool)!STKT_EQ(item, 0)) {
        char* item_type = name;
        if ((bool)STKT_EQ(kind, check_def_struct())) {
        item_type = tree_text(cx, tree_a(cx, item));
    }
        check_add_member(cx, tree_text(cx, item), item_type);
        item = tree_next(cx, item);
    }
        check_add_def(cx, pos, name, name, kind, first);
}

void check_members(CheckCtx cx, int32_t id) {
        int32_t item = tree_a(cx, id);
        char* owner = tree_text(cx, id);
        while ((bool)!STKT_EQ(item, 0)) {
        char* name = tree_text(cx, item);
        int32_t earlier = tree_a(cx, id);
        while ((bool)!STKT_EQ(earlier, item)) {
        if ((bool)STKT_EQ(tree_text(cx, earlier), name)) {
        check_fail(cx, item, stkt_format("'%s' already has '%s'", STKT_STR(owner), STKT_STR(name)));
        break;
    }
        earlier = tree_next(cx, earlier);
    }
        if ((bool)STKT_EQ(tree_kind(cx, item), "field")) {
        check_name(cx, tree_pos(cx, item), name);
        char* field_type = check_type(cx, tree_a(cx, item));
        if (check_starts(field_type, "str[")) {
        check_fail(cx, tree_a(cx, item), stkt_format("a field of type %s is not supported yet", STKT_STR(field_type)));
    }
        int32_t field_def = check_find_def(cx, field_type, "type");
        if ((bool)STKT_EQ(field_type, owner)) {
        check_fail(cx, tree_a(cx, item), stkt_format("'%s' cannot contain itself, use a list: [%s]", STKT_STR(owner), STKT_STR(owner)));
    } else {
        if ((bool)((bool)(field_def > check_find_def(cx, owner, "type")) && (bool)STKT_EQ(check_def_kind(cx, field_def), check_def_struct()))) {
        check_fail(cx, tree_a(cx, item), stkt_format("'%s' must be defined above '%s' to be a field of it", STKT_STR(field_type), STKT_STR(owner)));
    }
    }
    }
        item = tree_next(cx, item);
    }
}

void check_collect_fn(CheckCtx cx, int32_t id, bool is_exported) {
        char* name = tree_text(cx, id);
        int32_t first = tree_count(cx.mem_names);
        int32_t kind = check_def_private();
        if (is_exported) {
        kind = check_def_fn();
    }
        check_name(cx, tree_pos(cx, id), name);
        int32_t param = tree_a(cx, id);
        while ((bool)!STKT_EQ(param, 0)) {
        check_add_member(cx, tree_text(cx, param), tree_text(cx, tree_a(cx, param)));
        param = tree_next(cx, param);
    }
        char* alias = tree_str(cx.mod_aliases, tree_get(cx.state, state_file()));
        char* full_name = name;
        if ((bool)(STKT_LEN(alias) > 0)) {
        full_name = STKT_ADD(STKT_ADD(alias, "."), name);
    }
        check_add_def(cx, tree_pos(cx, id), full_name, tree_text(cx, tree_b(cx, id)), kind, first);
}

void check_builtin(CheckCtx cx, char* spec) {
        int32_t first = tree_count(cx.mem_names);
        int32_t n = STKT_LEN(spec);
        int32_t start = 0;
        int32_t word = 0;
        char* name = "";
        char* ret_type = "";
        while ((bool)(start < n)) {
        int32_t end = start;
        while ((bool)((bool)(end < n) && (bool)!STKT_EQ(spec[__stkt_at(end, STKT_COUNT(spec), STKT_FILE, 1755)], ' '))) {
        end = STKT_ADD(end, 1);
    }
        char* text = stkt_str_slice(spec, start, end);
        if ((bool)STKT_EQ(word, 0)) {
        name = text;
    }
        if ((bool)STKT_EQ(word, 1)) {
        ret_type = text;
    }
        if ((bool)(word > 1)) {
        check_add_member(cx, text, text);
    }
        word = STKT_ADD(word, 1);
        start = STKT_ADD(end, 1);
    }
        check_add_def(cx, 0, name, ret_type, check_def_fn(), first);
}

void check_builtins(CheckCtx cx) {
        check_builtin(cx, "stkt_file_exists bool str");
        check_builtin(cx, "stkt_file_write bool str str");
        check_builtin(cx, "stkt_file_read str str");
        check_builtin(cx, "stkt_file_append bool str str");
        check_builtin(cx, "stkt_file_size i32 str");
        check_builtin(cx, "stkt_args_count i32");
        check_builtin(cx, "stkt_get_args [str]");
        check_builtin(cx, "stkt_get_env str str");
        check_builtin(cx, "stkt_system i32 str");
        check_builtin(cx, "stkt_exe_dir str");
        check_builtin(cx, "stkt_exit void i32");
        check_builtin(cx, "__stkt_set_err void");
        check_builtin(cx, "__stkt_clear_err void");
        check_builtin(cx, "stkt_time_now_ms i64");
        check_builtin(cx, "stkt_time_now_us i64");
        check_builtin(cx, "stkt_time_sleep_ms void i32");
        check_builtin(cx, "stkt_http_get i32 str");
        check_builtin(cx, "stkt_http_post i32 str str str");
        check_builtin(cx, "stkt_http_status i32 i32");
        check_builtin(cx, "stkt_http_body str i32");
        check_builtin(cx, "stkt_http_close void i32");
        check_builtin(cx, "stkt_net_set_header bool str str");
        check_builtin(cx, "stkt_net_clear_headers void");
        check_builtin(cx, "stkt_net_set_timeout void i32");
        check_builtin(cx, "stkt_net_error str");
        check_builtin(cx, "stkt_ws_connect i32 str");
        check_builtin(cx, "stkt_ws_send bool i32 str");
        check_builtin(cx, "stkt_ws_recv str i32 i32");
        check_builtin(cx, "stkt_ws_is_open bool i32");
        check_builtin(cx, "stkt_ws_close void i32");
        check_builtin(cx, "stkt_arena_create i64 i32");
        check_builtin(cx, "stkt_arena_alloc_str str i64 str");
        check_builtin(cx, "stkt_arena_reset void i64");
        check_builtin(cx, "stkt_arena_destroy void i64");
}

CheckCtx check_in_file(CheckCtx cx, int32_t file) {
        tree_set(cx.state, state_file(), file);
        return (CheckCtx){tree_str(cx.mod_srcs, file), tree_str(cx.mod_paths, file), cx.nodes, cx.texts, cx.errs, cx.state, cx.def_names, cx.def_types, cx.def_info, cx.mem_names, cx.mem_types, cx.var_names, cx.var_types, cx.var_info, cx.mod_paths, cx.mod_srcs, cx.mod_aliases, cx.mod_roots, cx.mod_starts, cx.marks};
}

void check_load(CheckCtx cx, char* path, char* alias) {
        int32_t file = tree_count(cx.mod_paths);
        tree_push_str(cx.mod_paths, path);
        tree_push_str(cx.mod_srcs, read_text(path));
        tree_push_str(cx.mod_aliases, alias);
        tree_push(cx.mod_starts, tree_size(cx.marks));
        char* code = tree_str(cx.mod_srcs, file);
        int32_t size = STKT_LEN(code);
        while ((bool)(size >= 0)) {
        tree_push(cx.marks, 0);
        size = size - 1;
    }
        CheckCtx here = check_in_file(cx, file);
        int32_t root = build_tree(here);
        tree_push(cx.mod_roots, root);
        int32_t stmt = tree_a(here, root);
        while ((bool)!STKT_EQ(stmt, 0)) {
        int32_t decl = stmt;
        bool is_exported = ((bool)0);
        if ((bool)((bool)STKT_EQ(tree_kind(here, stmt), "export") && (bool)!STKT_EQ(tree_a(here, stmt), 0))) {
        decl = tree_a(here, stmt);
        is_exported = ((bool)1);
    }
        char* kind = tree_kind(here, decl);
        if ((bool)STKT_EQ(kind, "fn")) {
        check_collect_fn(here, decl, (bool)(is_exported || check_export_later(here, root, tree_text(here, decl))));
    }
        if ((bool)((bool)STKT_EQ(kind, "struct") || (bool)STKT_EQ(kind, "enum"))) {
        check_collect_type(here, decl);
    }
        if ((bool)STKT_EQ(kind, "incl")) {
        check_incl(here, decl);
        tree_set(here.state, state_file(), file);
    }
        stmt = tree_next(here, stmt);
    }
}

bool check_export_later(CheckCtx cx, int32_t root, char* name) {
        int32_t stmt = tree_a(cx, root);
        while ((bool)!STKT_EQ(stmt, 0)) {
        if ((bool)((bool)((bool)STKT_EQ(tree_kind(cx, stmt), "export") && (bool)STKT_EQ(tree_a(cx, stmt), 0)) && (bool)STKT_EQ(tree_text(cx, stmt), name))) {
        return ((bool)1);
    }
        stmt = tree_next(cx, stmt);
    }
        return ((bool)0);
}

void check_incl(CheckCtx cx, int32_t id) {
        char* raw = tree_text(cx, id);
        char* alias = "";
        if ((bool)!STKT_EQ(tree_a(cx, id), 0)) {
        alias = tree_text(cx, tree_a(cx, id));
        check_add_def(cx, tree_pos(cx, id), alias, "", check_def_alias(), tree_count(cx.mem_names));
    }
        char* path = clean_module_path(raw);
        if (((bool)(!file_exists(path)))) {
        check_fail(cx, id, stkt_format("there is no module %s", STKT_STR(raw)));
        tree_set(cx.state, state_stop(), 1);
        return;
    }
        int32_t n = tree_count(cx.mod_paths);
        int32_t i = 0;
        while ((bool)(i < n)) {
        if ((bool)((bool)STKT_EQ(tree_str(cx.mod_paths, i), path) && (bool)STKT_EQ(tree_str(cx.mod_aliases, i), alias))) {
        return;
    }
        i = STKT_ADD(i, 1);
    }
        check_load(cx, path, alias);
}

int32_t check_program(char* path, stkt_slice_str mod_paths, stkt_slice_i32 mod_starts, stkt_slice_i32 marks) {
        stkt_slice_i32 nodes;
    STKT_SLICE_INIT(nodes);

        stkt_slice_str texts;
    STKT_SLICE_INIT(texts);

        stkt_slice_str errs;
    STKT_SLICE_INIT(errs);

        stkt_slice_i32 state;
    STKT_SLICE_INIT(state);
    STKT_SLICE_APPEND(state, (0));
    STKT_SLICE_APPEND(state, (0));
    STKT_SLICE_APPEND(state, (0));
    STKT_SLICE_APPEND(state, (0));
    STKT_SLICE_APPEND(state, (0));
    STKT_SLICE_APPEND(state, (0));
    STKT_SLICE_APPEND(state, (0));
    STKT_SLICE_APPEND(state, (0));

        stkt_slice_str def_names;
    STKT_SLICE_INIT(def_names);

        stkt_slice_str def_types;
    STKT_SLICE_INIT(def_types);

        stkt_slice_i32 def_info;
    STKT_SLICE_INIT(def_info);

        stkt_slice_str mem_names;
    STKT_SLICE_INIT(mem_names);

        stkt_slice_str mem_types;
    STKT_SLICE_INIT(mem_types);

        stkt_slice_str var_names;
    STKT_SLICE_INIT(var_names);

        stkt_slice_str var_types;
    STKT_SLICE_INIT(var_types);

        stkt_slice_i32 var_info;
    STKT_SLICE_INIT(var_info);

        stkt_slice_str mod_srcs;
    STKT_SLICE_INIT(mod_srcs);

        stkt_slice_str mod_aliases;
    STKT_SLICE_INIT(mod_aliases);

        stkt_slice_i32 mod_roots;
    STKT_SLICE_INIT(mod_roots);

        CheckCtx cx = (CheckCtx){"", path, nodes, texts, errs, state, def_names, def_types, def_info, mem_names, mem_types, var_names, var_types, var_info, mod_paths, mod_srcs, mod_aliases, mod_roots, mod_starts, marks};
        int32_t none = tree_new(cx, "none", 0, "");
        check_builtins(cx);
        check_load(cx, path, "");
        if ((bool)STKT_EQ(tree_get(state, state_stop()), 0)) {
        int32_t file = STKT_LEN(mod_paths) - 1;
        while ((bool)(file >= 0)) {
        CheckCtx here = check_in_file(cx, file);
        check_close(cx, 0);
        check_stmts(here, tree_a(here, tree_get(mod_roots, file)));
        file = file - 1;
    }
    }
        int32_t total = STKT_LEN(errs);
        int32_t i = 0;
        while ((bool)((bool)(i < total) && (bool)(i < 20))) {
        char* shown = STKT_ITEM(errs, i, 1927);
        printf("%s\n", STKT_STR(shown));
        i = STKT_ADD(i, 1);
    }
        if ((bool)(total > 20)) {
        int32_t rest = total - 20;
        printf("%s\n", stkt_format("... and %s more", STKT_STR(rest)));
    }
        if ((bool)(total > 0)) {
        char* count = check_plural(total, "error");
        printf("%s\n", STKT_STR(count));
    }
        return total;
}


#undef STKT_FILE
#define STKT_FILE "compiler/main.stkt"
int main(int argc, char** argv) {
    __stkt_argc = argc;
    __stkt_argv = argv;
    stkt_slice_str args = get_args();
    int32_t count = arg_count();
    stkt_slice_str files;
    STKT_SLICE_INIT(files);

    stkt_slice_i32 starts;
    STKT_SLICE_INIT(starts);

    stkt_slice_i32 marks;
    STKT_SLICE_INIT(marks);

    if ((bool)((bool)STKT_EQ(count, 3) && (bool)STKT_EQ(STKT_ITEM(args, 1, 23), "check"))) {
        char* checked_file = STKT_ITEM(args, 2, 24);
        if (((bool)(!file_exists(checked_file)))) {
        printf("%s\n", stkt_format("Stkt error: %s not found", STKT_STR(checked_file)));
        stkt_exit(1);
    }
        if ((bool)(check_program(STKT_ITEM(args, 2, 29), files, starts, marks) > 0)) {
        stkt_exit(1);
    }
        stkt_exit(0);
    }
    printf("%s\n", STKT_STR("========================================"));
    printf("%s\n", STKT_STR("=== Stkt Self-Hosted Compiler (v1.1) ==="));
    printf("%s\n", STKT_STR("========================================"));
    bool needs_file = (bool)((bool)STKT_EQ(count, 2) && ((bool)((bool)((bool)STKT_EQ(STKT_ITEM(args, 1, 39), "run") || (bool)STKT_EQ(STKT_ITEM(args, 1, 39), "build")) || (bool)STKT_EQ(STKT_ITEM(args, 1, 39), "check"))));
    if ((bool)((bool)((bool)((bool)(count <= 1) || needs_file) || (bool)STKT_EQ(STKT_ITEM(args, 1, 40), "-h")) || (bool)STKT_EQ(STKT_ITEM(args, 1, 40), "--help"))) {
        printf("%s\n", STKT_STR("Usage: stkt <command> [options]"));
        printf("%s\n", STKT_STR("  stkt run <file.stkt>            compile and run immediately"));
        printf("%s\n", STKT_STR("  stkt build <file.stkt> -o <bin> compile to standalone binary"));
        printf("%s\n", STKT_STR("  stkt check <file.stkt>          only look for mistakes"));
        stkt_exit(0);
    }
    char* mode = "run";
    char* source_file = "";
    char* output_bin = "output";
    if ((bool)((bool)(count >= 5) && (bool)STKT_EQ(STKT_ITEM(args, 3, 50), "-o"))) {
        output_bin = STKT_ITEM(args, 4, 51);
    }
    if ((bool)STKT_EQ(STKT_ITEM(args, 1, 53), "run")) {
        mode = "run";
        source_file = STKT_ITEM(args, 2, 55);
    } else {
        if ((bool)STKT_EQ(STKT_ITEM(args, 1, 56), "build")) {
        mode = "build";
        source_file = STKT_ITEM(args, 2, 58);
    } else {
        mode = "run";
        source_file = STKT_ITEM(args, 1, 62);
    }
    }
    if (((bool)(!file_exists(source_file)))) {
        printf("%s\n", stkt_format("Stkt error: %s not found", STKT_STR(source_file)));
        stkt_exit(1);
    }
    if ((bool)(check_program(source_file, files, starts, marks) > 0)) {
        stkt_exit(1);
    }
    char* program_source = read_text(source_file);
    char* full_c = parse_program(program_source, source_file, files, starts, marks);
    bool in_repo = file_exists("compiler/main.stkt");
    char* c_file = ".stkt_tmp.c";
    if (in_repo) {
        c_file = "compiler/generated_output.c";
    }
    write_text(c_file, full_c);
    if ((bool)STKT_EQ(mode, "run")) {
        output_bin = ".stkt_tmp";
    }
    char* libs = " -lm";
    char* marker = net_marker();
    if ((bool)STKT_EQ(stkt_str_slice(full_c, 0, STKT_LEN(marker)), marker)) {
        libs = " -lm -lcurl";
    }
    int32_t cc_status = system_cmd(STKT_ADD(STKT_ADD(STKT_ADD(STKT_ADD("cc -O3 ", c_file), " -o "), output_bin), libs));
    if (((bool)(!in_repo))) {
        system_cmd(STKT_ADD("rm -f ", c_file));
    }
    if ((bool)!STKT_EQ(cc_status, 0)) {
        stkt_exit(1);
    }
    if ((bool)STKT_EQ(mode, "run")) {
        system_cmd("./.stkt_tmp; rm -f .stkt_tmp");
    }
    return 0;
}
