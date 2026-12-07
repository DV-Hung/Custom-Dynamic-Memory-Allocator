#include "allocator.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

static void test_basic_allocate_and_free(void)
{
    MemoryAllocator allocator;
    assert(allocator_init(&allocator, 4096) == 0);

    char *text = memory_alloc(&allocator, 32);
    assert(text != NULL);
    strcpy(text, "memory allocator test");
    assert(strcmp(text, "memory allocator test") == 0);

    assert(memory_free(&allocator, text) == 0);
    assert(memory_free(&allocator, text) == -1); /* double free */

    MemoryStats stats;
    assert(memory_stats(&allocator, &stats) == 0);
    assert(stats.used_blocks == 0);
    assert(stats.allocation_count == 0);
    assert(stats.free_blocks == 1); /* adjacent free blocks coalesce */

    allocator_destroy(&allocator);
}

static void test_alignment(void)
{
    MemoryAllocator allocator;
    assert(allocator_init(&allocator, 4096) == 0);

    void *p1 = memory_alloc(&allocator, 1);
    void *p2 = memory_alloc(&allocator, sizeof(long double));
    assert(p1 != NULL && p2 != NULL);
    assert((uintptr_t)p1 % _Alignof(max_align_t) == 0);
    assert((uintptr_t)p2 % _Alignof(max_align_t) == 0);

    memory_free(&allocator, p1);
    memory_free(&allocator, p2);
    allocator_destroy(&allocator);
}

static void test_realloc(void)
{
    MemoryAllocator allocator;
    assert(allocator_init(&allocator, 4096) == 0);

    char *p = memory_alloc(&allocator, 16);
    assert(p != NULL);
    strcpy(p, "hello");

    char *larger = memory_realloc(&allocator, p, 128);
    assert(larger != NULL);
    assert(strcmp(larger, "hello") == 0);

    char *smaller = memory_realloc(&allocator, larger, 8);
    assert(smaller != NULL);
    assert(strcmp(smaller, "hello") == 0);

    memory_free(&allocator, smaller);
    allocator_destroy(&allocator);
}

static void test_invalid_free(void)
{
    MemoryAllocator allocator;
    assert(allocator_init(&allocator, 1024) == 0);

    int outside = 10;
    assert(memory_free(&allocator, &outside) == -1);
    allocator_destroy(&allocator);
}

static void test_exhaustion_and_reuse(void)
{
    MemoryAllocator allocator;
    assert(allocator_init(&allocator, 512) == 0);

    void *p = memory_alloc(&allocator, 200);
    assert(p != NULL);
    void *too_large = memory_alloc(&allocator, 10000);
    assert(too_large == NULL);

    assert(memory_free(&allocator, p) == 0);
    void *reused = memory_alloc(&allocator, 200);
    assert(reused != NULL);

    memory_free(&allocator, reused);
    allocator_destroy(&allocator);
}

int main(void)
{
    test_basic_allocate_and_free();
    test_alignment();
    test_realloc();
    test_invalid_free();
    test_exhaustion_and_reuse();

    puts("All allocator tests passed.");
    return 0;
}
