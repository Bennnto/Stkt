/* Stkt HTTP and WebSocket client runtime (libcurl).
 * Both compilers paste this file into the generated C when a program includes
 * "http" or "ws"; such programs are linked with -lcurl. */
#if defined(__has_include)
#if !__has_include(<curl/curl.h>)
#error "Stkt http/ws modules need the libcurl development files (Debian/Ubuntu: libcurl4-openssl-dev, Fedora: libcurl-devel)"
#endif
#endif
#include <curl/curl.h>
#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <time.h>

/* WebSocket API: added in libcurl 7.86.0, officially supported since 8.11.0 */
#if LIBCURL_VERSION_NUM >= 0x075600
#define STKT_HAS_WS 1
#else
#define STKT_HAS_WS 0
#endif
#define STKT_NET_UNUSED __attribute__((unused))

typedef struct { char* data; size_t len; size_t cap; } __stkt_net_buf;
typedef struct { bool used; int32_t status; __stkt_net_buf body; } __stkt_http_res;
typedef struct { CURL* curl; bool open; __stkt_net_buf partial; } __stkt_ws_sock;

static char __stkt_net_error[CURL_ERROR_SIZE + 64] = "";
static struct curl_slist* __stkt_net_headers = NULL;
static long __stkt_net_timeout_ms = 30000;
/* Handles are index + 1, so 0 always means "no response" / "no socket" */
static __stkt_http_res* __stkt_http_table = NULL;
static int32_t __stkt_http_count = 0;
static __stkt_ws_sock* __stkt_ws_table = NULL;
static int32_t __stkt_ws_count = 0;

static STKT_NET_UNUSED void __stkt_net_fail(const char* msg) {
    snprintf(__stkt_net_error, sizeof(__stkt_net_error), "%s", msg ? msg : "unknown error");
    __stkt_set_err();
}

/* Every network operation starts clean, so .or() only sees its own failure */
static STKT_NET_UNUSED void __stkt_net_begin(void) {
    static bool ready = false;
    if (!ready) {
        curl_global_init(CURL_GLOBAL_DEFAULT);
        /* Writing to a connection the peer closed must be an error, not a signal */
        struct sigaction sa;
        if (sigaction(SIGPIPE, NULL, &sa) == 0 && sa.sa_handler == SIG_DFL) signal(SIGPIPE, SIG_IGN);
        ready = true;
    }
    __stkt_net_error[0] = '\0';
    __stkt_clear_err();
}

static STKT_NET_UNUSED bool __stkt_net_append(__stkt_net_buf* b, const char* data, size_t n) {
    if (n > SIZE_MAX / 2 - b->len - 1) return false;
    if (b->len + n + 1 > b->cap) {
        size_t cap = b->cap ? b->cap : 1024;
        while (cap < b->len + n + 1) cap *= 2;
        char* grown = (char*)realloc(b->data, cap);
        if (!grown) return false;
        b->data = grown;
        b->cap = cap;
    }
    if (n) memcpy(b->data + b->len, data, n);
    b->len += n;
    b->data[b->len] = '\0';
    return true;
}

static STKT_NET_UNUSED void __stkt_net_buf_free(__stkt_net_buf* b) {
    free(b->data);
    b->data = NULL;
    b->len = 0;
    b->cap = 0;
}

static STKT_NET_UNUSED size_t __stkt_net_on_body(char* data, size_t size, size_t n, void* out) {
    return __stkt_net_append((__stkt_net_buf*)out, data, size * n) ? size * n : 0;
}

static STKT_NET_UNUSED char* stkt_net_error(void) { return strdup(__stkt_net_error); }

static STKT_NET_UNUSED void stkt_net_set_timeout(int32_t ms) { __stkt_net_timeout_ms = ms > 0 ? ms : 30000; }

/* Builds "Name: value"; CR/LF would let a value inject extra headers */
static STKT_NET_UNUSED struct curl_slist* __stkt_net_add_header(struct curl_slist* list, const char* name, const char* value, bool* ok) {
    *ok = false;
    if (!name || !value || !*name || strpbrk(name, ":\r\n \t") || strpbrk(value, "\r\n")) return list;
    size_t n = strlen(name) + strlen(value) + 3;
    char* line = (char*)malloc(n);
    if (!line) return list;
    /* "Name;" is how libcurl spells a header with an empty value */
    if (*value) snprintf(line, n, "%s: %s", name, value);
    else snprintf(line, n, "%s;", name);
    struct curl_slist* grown = curl_slist_append(list, line);
    free(line);
    if (!grown) return list;
    *ok = true;
    return grown;
}

static STKT_NET_UNUSED bool stkt_net_set_header(const char* name, const char* value) {
    bool ok;
    __stkt_net_begin();
    __stkt_net_headers = __stkt_net_add_header(__stkt_net_headers, name, value, &ok);
    if (!ok) __stkt_net_fail("invalid header name or value");
    return ok;
}

static STKT_NET_UNUSED void stkt_net_clear_headers(void) {
    curl_slist_free_all(__stkt_net_headers);
    __stkt_net_headers = NULL;
}

/* Options shared by HTTP requests and the WebSocket handshake. Certificate
 * verification is libcurl's default and is deliberately never turned off. */
static STKT_NET_UNUSED CURL* __stkt_net_open(const char* url, const char* protocols, char* errbuf) {
    CURL* c = curl_easy_init();
    if (!c) return NULL;
    errbuf[0] = '\0';
    curl_easy_setopt(c, CURLOPT_ERRORBUFFER, errbuf);
    curl_easy_setopt(c, CURLOPT_URL, url ? url : "");
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_USERAGENT, "stkt/1.1");
    curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, __stkt_net_timeout_ms);
#if LIBCURL_VERSION_NUM >= 0x075500
    curl_easy_setopt(c, CURLOPT_PROTOCOLS_STR, protocols);
    curl_easy_setopt(c, CURLOPT_REDIR_PROTOCOLS_STR, protocols);
#else
    (void)protocols;
    curl_easy_setopt(c, CURLOPT_PROTOCOLS, (long)(CURLPROTO_HTTP | CURLPROTO_HTTPS));
    curl_easy_setopt(c, CURLOPT_REDIR_PROTOCOLS, (long)(CURLPROTO_HTTP | CURLPROTO_HTTPS));
#endif
    return c;
}

/* body == NULL sends GET, anything else sends POST */
static STKT_NET_UNUSED int32_t __stkt_http_request(const char* url, const char* body, const char* content_type) {
    char errbuf[CURL_ERROR_SIZE];
    __stkt_net_begin();

    struct curl_slist* headers = NULL;
    bool ok = true;
    if (body && content_type && *content_type) {
        headers = __stkt_net_add_header(headers, "Content-Type", content_type, &ok);
    }
    for (struct curl_slist* h = __stkt_net_headers; h && ok; h = h->next) {
        struct curl_slist* grown = curl_slist_append(headers, h->data);
        if (grown) headers = grown;
        else ok = false;
    }
    CURL* c = ok ? __stkt_net_open(url, "http,https", errbuf) : NULL;
    if (!c) {
        curl_slist_free_all(headers);
        __stkt_net_fail(ok ? "could not initialise libcurl" : "invalid content type");
        return 0;
    }

    __stkt_net_buf out = {NULL, 0, 0};
    curl_easy_setopt(c, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(c, CURLOPT_MAXREDIRS, 10L);
    curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, "");
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, __stkt_net_on_body);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &out);
    if (body) {
        curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE_LARGE, (curl_off_t)strlen(body));
        curl_easy_setopt(c, CURLOPT_POSTFIELDS, body);
    }

    CURLcode rc = curl_easy_perform(c);
    long status = 0;
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &status);
    curl_easy_cleanup(c);
    curl_slist_free_all(headers);
    if (rc != CURLE_OK) {
        __stkt_net_buf_free(&out);
        __stkt_net_fail(errbuf[0] ? errbuf : curl_easy_strerror(rc));
        return 0;
    }

    int32_t slot = 0;
    while (slot < __stkt_http_count && __stkt_http_table[slot].used) slot++;
    if (slot == __stkt_http_count) {
        __stkt_http_res* grown = (__stkt_http_res*)realloc(__stkt_http_table, sizeof(*grown) * (size_t)(slot + 1));
        if (!grown) {
            __stkt_net_buf_free(&out);
            __stkt_net_fail("out of memory");
            return 0;
        }
        __stkt_http_table = grown;
        __stkt_http_count = slot + 1;
    }
    __stkt_http_table[slot].used = true;
    __stkt_http_table[slot].status = (int32_t)status;
    __stkt_http_table[slot].body = out;
    return slot + 1;
}

static STKT_NET_UNUSED int32_t stkt_http_get(const char* url) { return __stkt_http_request(url, NULL, NULL); }

static STKT_NET_UNUSED int32_t stkt_http_post(const char* url, const char* body, const char* content_type) {
    return __stkt_http_request(url, body ? body : "", content_type);
}

static STKT_NET_UNUSED __stkt_http_res* __stkt_http_find(int32_t res) {
    if (res < 1 || res > __stkt_http_count || !__stkt_http_table[res - 1].used) return NULL;
    return &__stkt_http_table[res - 1];
}

/* status/body keep the message of a failed request: http.body(http.get(url)).or("") */
static STKT_NET_UNUSED int32_t stkt_http_status(int32_t res) {
    __stkt_http_res* r = __stkt_http_find(res);
    if (!r) { __stkt_set_err(); return 0; }
    return r->status;
}

/* Returns a copy, so the string stays valid after close */
static STKT_NET_UNUSED char* stkt_http_body(int32_t res) {
    __stkt_http_res* r = __stkt_http_find(res);
    if (!r) { __stkt_set_err(); return strdup(""); }
    return strdup(r->body.data ? r->body.data : "");
}

static STKT_NET_UNUSED void stkt_http_close(int32_t res) {
    __stkt_http_res* r = __stkt_http_find(res);
    if (!r) return;
    __stkt_net_buf_free(&r->body);
    r->used = false;
}

static STKT_NET_UNUSED __stkt_ws_sock* __stkt_ws_find(int32_t sock) {
    if (sock < 1 || sock > __stkt_ws_count || !__stkt_ws_table[sock - 1].curl) return NULL;
    return &__stkt_ws_table[sock - 1];
}

static STKT_NET_UNUSED bool stkt_ws_is_open(int32_t sock) {
    __stkt_ws_sock* s = __stkt_ws_find(sock);
    return s && s->open;
}

static STKT_NET_UNUSED int64_t __stkt_net_now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

/* Waits until the socket is ready; false on timeout or error */
static STKT_NET_UNUSED bool __stkt_ws_wait(CURL* c, short events, int64_t deadline) {
    curl_socket_t fd = CURL_SOCKET_BAD;
    if (curl_easy_getinfo(c, CURLINFO_ACTIVESOCKET, &fd) != CURLE_OK || fd == CURL_SOCKET_BAD) return false;
    for (;;) {
        int64_t left = deadline - __stkt_net_now_ms();
        if (left <= 0) return false;
        struct pollfd p = {fd, events, 0};
        int n = poll(&p, 1, (int)left);
        if (n > 0) return true;
        if (n < 0 && errno != EINTR) return false;
    }
}

#if STKT_HAS_WS
static STKT_NET_UNUSED int32_t stkt_ws_connect(const char* url) {
    char errbuf[CURL_ERROR_SIZE];
    __stkt_net_begin();
    const curl_version_info_data* info = curl_version_info(CURLVERSION_NOW);
    bool supported = false;
    for (const char* const* p = info->protocols; *p; p++) {
        if (strcmp(*p, "ws") == 0) supported = true;
    }
    if (!supported) {
        __stkt_net_fail("this libcurl was built without WebSocket support");
        return 0;
    }
    CURL* c = __stkt_net_open(url, "ws,wss", errbuf);
    if (!c) { __stkt_net_fail("could not initialise libcurl"); return 0; }
    curl_easy_setopt(c, CURLOPT_HTTPHEADER, __stkt_net_headers);
    curl_easy_setopt(c, CURLOPT_CONNECT_ONLY, 2L);
    CURLcode rc = curl_easy_perform(c);
    if (rc != CURLE_OK) {
        __stkt_net_fail(errbuf[0] ? errbuf : curl_easy_strerror(rc));
        curl_easy_cleanup(c);
        return 0;
    }
    /* These outlive neither this call (errbuf) nor the handshake (headers, timeout) */
    curl_easy_setopt(c, CURLOPT_ERRORBUFFER, NULL);
    curl_easy_setopt(c, CURLOPT_HTTPHEADER, NULL);
    curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, 0L);

    int32_t slot = 0;
    while (slot < __stkt_ws_count && __stkt_ws_table[slot].curl) slot++;
    if (slot == __stkt_ws_count) {
        __stkt_ws_sock* grown = (__stkt_ws_sock*)realloc(__stkt_ws_table, sizeof(*grown) * (size_t)(slot + 1));
        if (!grown) {
            curl_easy_cleanup(c);
            __stkt_net_fail("out of memory");
            return 0;
        }
        __stkt_ws_table = grown;
        __stkt_ws_count = slot + 1;
    }
    memset(&__stkt_ws_table[slot], 0, sizeof(__stkt_ws_table[slot]));
    __stkt_ws_table[slot].curl = c;
    __stkt_ws_table[slot].open = true;
    return slot + 1;
}

static STKT_NET_UNUSED bool stkt_ws_send(int32_t sock, const char* text) {
    __stkt_net_begin();
    __stkt_ws_sock* s = __stkt_ws_find(sock);
    if (!s || !s->open) { __stkt_net_fail("WebSocket is not open"); return false; }
    if (!text) text = "";
    size_t left = strlen(text);
    int64_t deadline = __stkt_net_now_ms() + __stkt_net_timeout_ms;
    for (;;) {
        size_t sent = 0;
        CURLcode rc = curl_ws_send(s->curl, text, left, &sent, 0, CURLWS_TEXT);
        if (rc != CURLE_OK && rc != CURLE_AGAIN) {
            s->open = false;
            __stkt_net_fail(curl_easy_strerror(rc));
            return false;
        }
        text += sent;
        left -= sent;
        if (rc == CURLE_OK && left == 0) return true;
        if (!__stkt_ws_wait(s->curl, POLLOUT, deadline)) {
            /* Part of a frame may be on the wire, so the stream is unusable */
            s->open = false;
            __stkt_net_fail("timed out sending WebSocket message");
            return false;
        }
    }
}

/* Returns the next complete text message. A partly received message survives a
 * timeout and is finished by the next call. */
static STKT_NET_UNUSED char* stkt_ws_recv(int32_t sock, int32_t timeout_ms) {
    __stkt_net_begin();
    __stkt_ws_sock* s = __stkt_ws_find(sock);
    if (!s || !s->open) { __stkt_net_fail("WebSocket is not open"); return strdup(""); }
    int64_t deadline = __stkt_net_now_ms() + (timeout_ms > 0 ? timeout_ms : 0);
    for (;;) {
        char chunk[16384];
        size_t n = 0;
        const struct curl_ws_frame* meta = NULL;
        CURLcode rc = curl_ws_recv(s->curl, chunk, sizeof(chunk), &n, &meta);
        if (rc == CURLE_AGAIN) {
            if (__stkt_ws_wait(s->curl, POLLIN, deadline)) continue;
            __stkt_net_fail("timed out waiting for WebSocket message");
            return strdup("");
        }
        if (rc != CURLE_OK || !meta || (meta->flags & CURLWS_CLOSE)) {
            s->open = false;
            __stkt_net_fail(rc == CURLE_OK || rc == CURLE_GOT_NOTHING ? "WebSocket closed by server" : curl_easy_strerror(rc));
            return strdup("");
        }
        if (meta->flags & (CURLWS_PING | CURLWS_PONG)) continue; /* libcurl answers pings */
        if (meta->flags & CURLWS_BINARY) {
            s->open = false;
            __stkt_net_fail("binary WebSocket messages are not supported");
            return strdup("");
        }
        if (!__stkt_net_append(&s->partial, chunk, n)) {
            s->open = false;
            __stkt_net_fail("out of memory");
            return strdup("");
        }
        if (meta->bytesleft == 0 && !(meta->flags & CURLWS_CONT)) {
            char* msg = s->partial.data;
            s->partial.data = NULL;
            s->partial.len = 0;
            s->partial.cap = 0;
            return msg;
        }
    }
}

static STKT_NET_UNUSED void stkt_ws_close(int32_t sock) {
    __stkt_ws_sock* s = __stkt_ws_find(sock);
    if (!s) return;
    if (s->open) {
        size_t sent = 0;
        curl_ws_send(s->curl, "\x03\xe8", 2, &sent, 0, CURLWS_CLOSE); /* 1000: normal closure */
    }
    curl_easy_cleanup(s->curl);
    __stkt_net_buf_free(&s->partial);
    s->curl = NULL;
    s->open = false;
}
#else
static STKT_NET_UNUSED int32_t stkt_ws_connect(const char* url) {
    (void)url;
    __stkt_net_begin();
    __stkt_net_fail("WebSocket needs libcurl 7.86 or newer");
    return 0;
}
static STKT_NET_UNUSED bool stkt_ws_send(int32_t sock, const char* text) { (void)text; stkt_ws_connect(NULL); return sock < 0; }
static STKT_NET_UNUSED char* stkt_ws_recv(int32_t sock, int32_t timeout_ms) { (void)sock; (void)timeout_ms; stkt_ws_connect(NULL); return strdup(""); }
static STKT_NET_UNUSED void stkt_ws_close(int32_t sock) { (void)sock; }
#endif
