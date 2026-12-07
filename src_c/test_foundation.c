#include "common.h"
#include "arena.h"
#include "strbuf.h"

int main(void) {
    printf("=== Testing Phase 1 Foundation ===\n");

    /* 1. Test Arena Allocator */
    printf("[1/3] Testing Arena Allocator... ");
    Arena arena;
    arena_init(&arena, 1024);

    int* nums = (int*)arena_alloc(&arena, sizeof(int) * 100);
    for (int i = 0; i < 100; i++) {
        nums[i] = i * 2;
    }
    assert(nums[99] == 198);

    char* s = arena_strdup(&arena, "Hello Stkt Native!");
    assert(strcmp(s, "Hello Stkt Native!") == 0);

    /* Allocate beyond initial 1024 to force chunk expansion */
    void* large = arena_alloc(&arena, 4096);
    assert(large != NULL);

    arena_reset(&arena);
    char* s2 = arena_strdup(&arena, "After Reset");
    assert(strcmp(s2, "After Reset") == 0);

    arena_destroy(&arena);
    printf("PASSED\n");

    /* 2. Test StringView */
    printf("[2/3] Testing StringView... ");
    StringView sv1 = sv_from_cstr("proc");
    StringView sv2 = sv_from_parts("proc_name", 4);
    assert(sv_eq(sv1, sv2));
    assert(sv_eq_cstr(sv1, "proc"));
    assert(!sv_eq_cstr(sv1, "fn"));
    printf("PASSED\n");

    /* 3. Test StrBuf */
    printf("[3/3] Testing StrBuf... ");
    StrBuf sb;
    strbuf_init(&sb);
    assert(sb.len == 0);
    assert(strcmp(sb.data, "") == 0);

    strbuf_append(&sb, "let x: i32 = ");
    strbuf_printf(&sb, "%d;", 42);
    assert(strcmp(sb.data, "let x: i32 = 42;") == 0);
    assert(sb.len == strlen("let x: i32 = 42;"));

    strbuf_append_char(&sb, '\n');
    strbuf_append_sv(&sb, sv_from_cstr("// Comment"));
    assert(strstr(sb.data, "// Comment") != NULL);

    /* Grow beyond default 64 cap */
    for (int i = 0; i < 50; i++) {
        strbuf_printf(&sb, " item_%d", i);
    }
    assert(sb.cap > 64);

    strbuf_reset(&sb);
    assert(sb.len == 0);
    assert(strcmp(sb.data, "") == 0);

    strbuf_free(&sb);
    assert(sb.data == NULL);
    assert(sb.len == 0);
    assert(sb.cap == 0);
    printf("PASSED\n");

    printf("\nAll Phase 1 tests passed successfully!\n");
    return 0;
}
