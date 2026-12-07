#ifndef ALLOCATOR_INTERNAL_H
#define ALLOCATOR_INTERNAL_H

#include "allocator.h"
#include <stddef.h>

struct MemoryBlock {
    size_t size;              /* payload capacity, excluding this header */
    int is_free;
    MemoryBlock *next;
    MemoryBlock *prev;
};

size_t allocator_header_size(void);
size_t allocator_align_up(size_t value);
int allocator_is_initialized(const MemoryAllocator *allocator);
MemoryBlock *allocator_find_payload(MemoryAllocator *allocator, const void *ptr);
void allocator_split_block(MemoryBlock *block, size_t wanted_size);
void allocator_coalesce(MemoryBlock *block);

#endif
