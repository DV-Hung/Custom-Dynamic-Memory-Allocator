# Custom Dynamic Memory Allocator in C

A learning project for a C Developer Intern portfolio. It implements a small,
fixed-size memory pool allocator with block metadata, allocation, deallocation,
reallocation, block splitting/coalescing, alignment, and usage statistics.

> This is an educational allocator backed by one system `malloc()` call. It is
> not a replacement for the platform allocator and is not intended for
> production use.

## Features

- Initialize and destroy a fixed-size memory pool.
- Allocate aligned memory from the pool (first-fit strategy).
- Free allocations and coalesce adjacent free blocks.
- Reallocate an existing block; preserve the original allocation on failure.
- Reject invalid pointers and double-free attempts.
- Report used/free blocks, payload bytes, largest free block, and peak usage.
- Unit tests for basic allocation, alignment, reallocation, invalid free,
  exhaustion, and reuse.

## Requirements

- GCC or Clang with C11 support
- Make
- Linux, macOS, or Windows with MinGW/MSYS2

## Build and run

```bash
make demo
./build/demo
```

Run tests:

```bash
make test
```

Clean generated binaries:

```bash
make clean
```

On Windows, use an MSYS2/MinGW terminal with `gcc` and `make` installed, or
compile the source files manually.

## API example

```c
#include "allocator.h"

int main(void)
{
    MemoryAllocator allocator;
    if (allocator_init(&allocator, 4096) != 0)
        return 1;

    char *buffer = memory_alloc(&allocator, 100);
    if (buffer == NULL) {
        allocator_destroy(&allocator);
        return 1;
    }

    /* Use buffer here. */
    memory_free(&allocator, buffer);
    allocator_destroy(&allocator);
    return 0;
}
```

## Design overview

The pool is one contiguous region obtained from the system allocator. Each
block begins with a `MemoryBlock` header containing:

- `size`: usable payload capacity in bytes
- `is_free`: whether the block is available
- `next` / `prev`: links in a doubly linked list

The allocator uses **first fit**: it scans from the first block and chooses
the first free block large enough for the request. If enough space remains,
the block is split. When a block is freed, adjacent free blocks are merged
(coalesced) to reduce external fragmentation.

Every payload address is aligned to `_Alignof(max_align_t)`. The reported
payload statistics exclude metadata and alignment padding.

## Important limitations

- Not thread-safe. Add a mutex before sharing one allocator across threads.
- No guard pages, canaries, quarantine, or protection against buffer overruns.
- Invalid-free detection only recognizes exact payload addresses belonging to
  this allocator. It cannot safely validate arbitrary memory corruption.
- `memory_realloc()` may move an allocation. Always use its returned pointer.
- `allocator_destroy()` releases the entire pool; outstanding pointers become
  invalid. Free allocations before destroying the allocator.
- This implementation is intended for learning and portfolio demonstration.

## Suggested extensions

1. Add allocation tags and a report of outstanding allocations.
2. Add a best-fit allocation strategy and compare fragmentation.
3. Add optional canary values to detect some buffer overruns.
4. Add a stress test with randomized allocate/free/realloc operations.
5. Add a mutex to make the allocator thread-safe.

## Repository structure

```text
include/       Public API
src/           Allocator implementation and internal definitions
tests/         Unit tests
examples/      Runnable demonstration
Makefile       Build and test commands
```

## CV description (use only after implementing and testing)

**Custom Dynamic Memory Allocator | C11**

- Built a fixed-size memory pool allocator in C with aligned allocation and deallocation.
- Implemented first-fit block selection, block splitting, and adjacent-block coalescing.
- Added reallocation, allocation statistics, and checks for invalid-free and double-free operations.
- Used pointers, structures, linked lists, and low-level memory operations to manage memory blocks.
- Wrote unit tests and debugged memory behavior using compiler warnings, GDB, and Valgrind.
