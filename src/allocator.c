#include "allocator_internal.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdalign.h>

size_t allocator_align_up(size_t value)
{
    const size_t alignment = alignof(max_align_t);
    size_t remainder = value % alignment;
    if (remainder == 0) return value;
    if (value > SIZE_MAX - (alignment - remainder)) return 0;
    return value + (alignment - remainder);
}

size_t allocator_header_size(void)
{
    return allocator_align_up(sizeof(MemoryBlock));
}

int allocator_is_initialized(const MemoryAllocator *allocator)
{
    return allocator != NULL && allocator->pool != NULL &&
           allocator->head != NULL && allocator->pool_size > 0;
}

int allocator_init(MemoryAllocator *allocator, size_t pool_size)
{
    if (allocator == NULL) return -1;
    memset(allocator, 0, sizeof(*allocator));

    size_t header_size = allocator_header_size();
    if (header_size == 0 || pool_size <= header_size) return -1;

    size_t aligned_pool_size = pool_size - (pool_size % alignof(max_align_t));
    if (aligned_pool_size <= header_size) return -1;

    void *pool = malloc(aligned_pool_size);
    if (pool == NULL) return -1;

    allocator->pool = pool;
    allocator->pool_size = aligned_pool_size;
    allocator->head = (MemoryBlock *)pool;
    allocator->head->size = aligned_pool_size - header_size;
    allocator->head->is_free = 1;
    allocator->head->next = NULL;
    allocator->head->prev = NULL;
    return 0;
}

void allocator_split_block(MemoryBlock *block, size_t wanted_size)
{
    size_t header_size = allocator_header_size();
    if (block == NULL || !block->is_free || block->size < wanted_size ||
        block->size - wanted_size < header_size + alignof(max_align_t)) {
        return;
    }

    unsigned char *new_header_address =
        (unsigned char *)block + header_size + wanted_size;
    MemoryBlock *new_block = (MemoryBlock *)new_header_address;

    new_block->size = block->size - wanted_size - header_size;
    new_block->is_free = 1;
    new_block->next = block->next;
    new_block->prev = block;

    if (new_block->next != NULL) new_block->next->prev = new_block;
    block->next = new_block;
    block->size = wanted_size;
}

void allocator_coalesce(MemoryBlock *block)
{
    size_t header_size = allocator_header_size();
    if (block == NULL || !block->is_free) return;

    if (block->next != NULL && block->next->is_free) {
        MemoryBlock *next = block->next;
        block->size += header_size + next->size;
        block->next = next->next;
        if (block->next != NULL) block->next->prev = block;
    }

    if (block->prev != NULL && block->prev->is_free) {
        MemoryBlock *prev = block->prev;
        prev->size += header_size + block->size;
        prev->next = block->next;
        if (prev->next != NULL) prev->next->prev = prev;
    }
}

void *memory_alloc(MemoryAllocator *allocator, size_t size)
{
    if (!allocator_is_initialized(allocator) || size == 0) return NULL;

    size_t wanted_size = allocator_align_up(size);
    if (wanted_size == 0) return NULL;

    for (MemoryBlock *block = allocator->head; block != NULL; block = block->next) {
        if (block->is_free && block->size >= wanted_size) {
            allocator_split_block(block, wanted_size);
            block->is_free = 0;
            allocator->used_payload_bytes += block->size;
            allocator->allocation_count++;
            if (allocator->used_payload_bytes > allocator->peak_used_payload_bytes)
                allocator->peak_used_payload_bytes = allocator->used_payload_bytes;
            return (unsigned char *)block + allocator_header_size();
        }
    }
    return NULL;
}

MemoryBlock *allocator_find_payload(MemoryAllocator *allocator, const void *ptr)
{
    if (!allocator_is_initialized(allocator) || ptr == NULL) return NULL;

    for (MemoryBlock *block = allocator->head; block != NULL; block = block->next) {
        void *payload = (unsigned char *)block + allocator_header_size();
        if (payload == ptr) return block;
    }
    return NULL;
}

int memory_free(MemoryAllocator *allocator, void *ptr)
{
    if (ptr == NULL) return 0;
    MemoryBlock *block = allocator_find_payload(allocator, ptr);
    if (block == NULL || block->is_free) return -1;

    block->is_free = 1;
    allocator->used_payload_bytes -= block->size;
    if (allocator->allocation_count > 0) allocator->allocation_count--;
    allocator_coalesce(block);
    return 0;
}

void *memory_realloc(MemoryAllocator *allocator, void *ptr, size_t new_size)
{
    if (ptr == NULL) return memory_alloc(allocator, new_size);
    if (new_size == 0) {
        (void)memory_free(allocator, ptr);
        return NULL;
    }

    MemoryBlock *block = allocator_find_payload(allocator, ptr);
    if (block == NULL || block->is_free) return NULL;

    size_t wanted_size = allocator_align_up(new_size);
    if (wanted_size == 0) return NULL;

    size_t old_size = block->size;
    if (wanted_size <= old_size) {
        allocator_split_block(block, wanted_size);
        size_t released = old_size - block->size;
        allocator->used_payload_bytes -= released;
        if (block->next != NULL && block->next->is_free)
            allocator_coalesce(block->next);
        return ptr;
    }

    if (block->next != NULL && block->next->is_free &&
        old_size + allocator_header_size() + block->next->size >= wanted_size) {
        MemoryBlock *next = block->next;
        block->size += allocator_header_size() + next->size;
        block->next = next->next;
        if (block->next != NULL) block->next->prev = block;
        allocator_split_block(block, wanted_size);
        allocator->used_payload_bytes += block->size - old_size;
        if (allocator->used_payload_bytes > allocator->peak_used_payload_bytes)
            allocator->peak_used_payload_bytes = allocator->used_payload_bytes;
        return ptr;
    }

    void *new_ptr = memory_alloc(allocator, new_size);
    if (new_ptr == NULL) return NULL;
    memcpy(new_ptr, ptr, old_size);
    (void)memory_free(allocator, ptr);
    return new_ptr;
}

int memory_stats(const MemoryAllocator *allocator, MemoryStats *stats)
{
    if (!allocator_is_initialized(allocator) || stats == NULL) return -1;

    memset(stats, 0, sizeof(*stats));
    stats->total_pool_bytes = allocator->pool_size;
    stats->used_payload_bytes = allocator->used_payload_bytes;
    stats->allocation_count = allocator->allocation_count;
    stats->peak_used_payload_bytes = allocator->peak_used_payload_bytes;

    size_t header_size = allocator_header_size();
    for (MemoryBlock *block = allocator->head; block != NULL; block = block->next) {
        stats->metadata_bytes += header_size;
        if (block->is_free) {
            stats->free_blocks++;
            stats->free_payload_bytes += block->size;
            if (block->size > stats->largest_free_block)
                stats->largest_free_block = block->size;
        } else {
            stats->used_blocks++;
        }
    }
    return 0;
}

void allocator_destroy(MemoryAllocator *allocator)
{
    if (allocator == NULL) return;
    free(allocator->pool);
    memset(allocator, 0, sizeof(*allocator));
}
