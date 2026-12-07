#include "allocator.h"

#include <stdio.h>
#include <string.h>

static void print_stats(const MemoryAllocator *allocator)
{
    MemoryStats stats;
    if (memory_stats(allocator, &stats) != 0) return;

    printf("\n--- Memory statistics ---\n");
    printf("Pool size:       %zu bytes\n", stats.total_pool_bytes);
    printf("Metadata:        %zu bytes\n", stats.metadata_bytes);
    printf("Used payload:    %zu bytes\n", stats.used_payload_bytes);
    printf("Free payload:    %zu bytes\n", stats.free_payload_bytes);
    printf("Used blocks:     %zu\n", stats.used_blocks);
    printf("Free blocks:     %zu\n", stats.free_blocks);
    printf("Largest free:    %zu bytes\n", stats.largest_free_block);
    printf("Active allocs:   %zu\n", stats.allocation_count);
    printf("Peak usage:      %zu bytes\n", stats.peak_used_payload_bytes);
}

int main(void)
{
    MemoryAllocator allocator;
    if (allocator_init(&allocator, 4096) != 0) {
        fprintf(stderr, "Failed to initialize allocator.\n");
        return 1;
    }

    char *name = memory_alloc(&allocator, 64);
    int *scores = memory_alloc(&allocator, 5 * sizeof(int));

    if (name == NULL || scores == NULL) {
        fprintf(stderr, "Allocation failed.\n");
        memory_free(&allocator, name);
        memory_free(&allocator, scores);
        allocator_destroy(&allocator);
        return 1;
    }

    strcpy(name, "C Developer Intern");
    for (int i = 0; i < 5; ++i) scores[i] = (i + 1) * 10;

    printf("Name: %s\nScores:", name);
    for (int i = 0; i < 5; ++i) printf(" %d", scores[i]);
    putchar('\n');

    print_stats(&allocator);

    memory_free(&allocator, name);
    memory_free(&allocator, scores);
    print_stats(&allocator);

    allocator_destroy(&allocator);
    return 0;
}
