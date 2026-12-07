#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include <stddef.h>

typedef struct MemoryBlock MemoryBlock;

typedef struct {
    void *pool;
    size_t pool_size;
    size_t used_payload_bytes;
    size_t allocation_count;
    size_t peak_used_payload_bytes;
    MemoryBlock *head;
} MemoryAllocator;

typedef struct {
    size_t total_pool_bytes;
    size_t metadata_bytes;
    size_t free_payload_bytes;
    size_t used_payload_bytes;
    size_t free_blocks;
    size_t used_blocks;
    size_t largest_free_block;
    size_t allocation_count;
    size_t peak_used_payload_bytes;
} MemoryStats;

/* Returns 0 on success, -1 on invalid input or allocation failure. */
int allocator_init(MemoryAllocator *allocator, size_t pool_size);

/* Allocates at least size bytes, aligned for any standard C object. */
void *memory_alloc(MemoryAllocator *allocator, size_t size);

/* Frees a pointer returned by memory_alloc/memory_realloc. Invalid pointers
   and double frees are ignored and reported with -1. */
int memory_free(MemoryAllocator *allocator, void *ptr);

/* Resizes an allocation. On failure, the original allocation remains valid. */
void *memory_realloc(MemoryAllocator *allocator, void *ptr, size_t new_size);

/* Writes a snapshot of allocator statistics. */
int memory_stats(const MemoryAllocator *allocator, MemoryStats *stats);

/* Releases the backing pool and resets the allocator. */
void allocator_destroy(MemoryAllocator *allocator);

#endif
