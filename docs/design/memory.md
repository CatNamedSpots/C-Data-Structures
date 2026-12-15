# Memory Design

> **Status:** agreed design for the initial CDS memory subsystem; public signatures below are proposed for implementation review against the existing core.
>
> **Related documents:** [Core Design](core.md) · [Style Guide](../STYLE_GUIDE.md)

## 1. Purpose and scope

The memory subsystem provides a common interface for allocating, resizing and releasing memory in C-Data-Structures (CDS). Owning containers must use this interface rather than calling the C standard library allocation functions directly.

CDS will initially provide two implementations:

- **Heap allocator:** the default, general-purpose allocator wrapping the C standard library.
- **Arena allocator:** a bump allocator that reserves memory in blocks and reclaims allocations in bulk.

Users may also supply their own allocator implementations. The initial subsystem targets C17, introduces no external runtime dependencies and prioritises correctness, portability and simplicity over speculative optimisation.

### Goals

- Allow explicit selection of interchangeable allocation strategies.
- Support fundamental C alignment, checked arithmetic and predictable error handling.
- Preserve existing allocations and valid allocator state when an operation fails.
- Provide a bounded or optionally growing arena without relocating its backing blocks.
- Expose useful arena statistics without tracking individual allocations.

### Non-goals

Individual arena reclamation, free lists, coalescing, garbage collection, extended alignment, internal thread synchronisation, nested arenas, custom arena backing allocators, general-purpose allocation tracking and container implementations are outside the initial scope. Performance benchmarking is a follow-up to the correctness work, not a prerequisite for the initial implementation.

## 2. Architecture

```mermaid
flowchart TD
    A[CDS containers and user code] --> B[Common allocator API]
    B --> C[Default heap allocator]
    B --> D[Arena allocator]
    B --> E[User-defined allocator]
    D --> C
    C --> F[C standard library: malloc / realloc / free]
    D --> G[Initial block and optional growth blocks]
```

The common API validates arguments and dispatches operations through function pointers. It does not need to know how each allocator obtains or manages memory. The heap and arena are independent allocation strategies, not separate public allocation APIs.

The arena obtains its management structure, block descriptors and backing memory exclusively through the default CDS heap allocator. No other backing allocator can be selected initially.

### Proposed source layout

```text
include/cds/
    allocator.h
    arena.h
src/core/memory/
    allocator.c
    heap.c
    arena.c
tests/memory/
    test_allocator.c
    test_heap.c
    test_arena.c
docs/design/
    memory.md
```

The layout may be adapted to the repository's existing conventions. The default heap implementation does not need a separate public header; its accessor belongs to the common interface. Internal block types remain private.

## 3. Common allocator interface

The allocator is an open interface consisting of a context pointer and three mandatory callbacks.

```c
typedef struct {
    cds_status_t status;
    void *ptr;
} cds_alloc_result_t;

typedef cds_alloc_result_t (*cds_alloc_fn)(
    void *context, size_t size, size_t alignment
);

typedef cds_alloc_result_t (*cds_realloc_fn)(
    void *context, void *ptr, size_t old_size,
    size_t new_size, size_t alignment
);

typedef cds_status_t (*cds_free_fn)(
    void *context, void *ptr
);

typedef struct {
    void *context;
    cds_alloc_fn alloc;
    cds_realloc_fn realloc;
    cds_free_fn free;
} cds_allocator_t;
```

`context` is an optional pointer to implementation-specific state. The default heap allocator uses `NULL`; an arena uses a pointer to its owning `cds_arena_t`. Each callback receives the context unchanged.

All three callbacks are mandatory, including `free` for allocators that do not individually reclaim memory. A `NULL` context is valid. A `NULL` allocator or an allocator missing any callback is invalid. The common wrappers validate the interface before processing the request.

Custom allocators must honour the common contracts, including alignment, data preservation and failure semantics. The wrappers trust valid callbacks to implement these contracts; they do not maintain records of user allocations or attempt to repair noncompliant callback results.

### 3.1 Public allocator API

The following declarations belong in `include/cds/allocator.h`. The header must include the standard definitions and existing CDS status declaration it needs.

```c
const cds_allocator_t *cds_allocator_default(void);

cds_alloc_result_t cds_allocator_alloc(
    const cds_allocator_t *allocator, size_t size
);
cds_alloc_result_t cds_allocator_alloc_aligned(
    const cds_allocator_t *allocator, size_t size, size_t alignment
);

cds_alloc_result_t cds_allocator_calloc(
    const cds_allocator_t *allocator, size_t count, size_t element_size
);
cds_alloc_result_t cds_allocator_calloc_aligned(
    const cds_allocator_t *allocator, size_t count,
    size_t element_size, size_t alignment
);

cds_alloc_result_t cds_allocator_realloc(
    const cds_allocator_t *allocator, void *ptr,
    size_t old_size, size_t new_size
);
cds_alloc_result_t cds_allocator_realloc_aligned(
    const cds_allocator_t *allocator, void *ptr,
    size_t old_size, size_t new_size, size_t alignment
);

cds_status_t cds_allocator_free(
    const cds_allocator_t *allocator, void *ptr
);
```

### 3.2 Error handling

Allocations and reallocations return a `cds_alloc_result_t` by value. No dynamic memory is needed to return the result itself.

| Outcome | Status | Pointer |
| --- | --- | --- |
| Success | `CDS_OK` | Non-NULL, usable pointer |
| Failure | Non-success CDS status | `NULL` |

CDS must distinguish invalid arguments, arithmetic overflow and allocation failure. An exhausted fixed arena or a request that cannot fit under its configured maximum is an allocation failure. Invalid or unsupported alignment is an invalid argument. Use the existing core status codes and checked helpers; verify their actual names before implementation. `CDS_OK` and `CDS_ERR_ALLOC` are the names used in the existing design guide, not independently verified declarations. Do not introduce a parallel error system or invent new numeric values.

CDS does not print unsolicited messages, set a library-global last error or terminate the application. The caller decides how to handle errors. Failed allocation, reallocation and arena creation must not leak memory or corrupt state.

### 3.3 Allocation and alignment

Allocation requests specify a size in bytes. The allocator does not know the type, number of objects or intended use of those bytes.

- Zero-size requests return an invalid argument error.
- `alloc` and `realloc` use `_Alignof(max_align_t)` by default.
- Explicit alignment must be a nonzero power of two no greater than `_Alignof(max_align_t)`.
- Fundamental alignment only is supported initially; extended alignment is rejected.
- Successful allocation returns a pointer meeting the requested alignment and providing at least the requested number of accessible bytes.
- Ordinary allocation leaves bytes uninitialised. Do not assume they are zero.
- `calloc` checks `count * element_size` for overflow before allocating; a zero count or element size is invalid. After a successful allocation, it writes zero to all requested bytes using `memset`. All-bits-zero is not a portable guarantee of a null pointer or every possible typed zero representation.

The non-aligned wrappers delegate to the aligned forms. The `calloc` wrappers can use the normal allocation callback and do not require a fourth allocator callback.

### 3.4 Reallocation

Reallocation resizes an existing allocation, not its alignment requirements.

| Request | Behaviour |
| --- | --- |
| `ptr == NULL` | Invalid argument, regardless of sizes |
| `old_size == 0` or `new_size == 0` | Invalid argument |
| `old_size == new_size` | Success; return original pointer without resizing |
| `new_size > old_size` | Preserve the original bytes; extra bytes are uninitialised |
| `new_size < old_size` | Preserve the first `new_size` bytes |
| Resize fails | Return error and NULL; original allocation remains valid and unchanged |

The caller supplies the original logical allocation size in bytes and the original alignment. Use `realloc_aligned` for allocations with explicitly selected alignment; the ordinary wrapper is for allocations made with the default alignment. A successful resize preserves the first `min(old_size, new_size)` bytes and the original alignment guarantee. Always use the returned pointer on success; do not rely on old aliases remaining usable. The original pointer must be retained until success is confirmed.

### 3.5 Deallocation and pointer validity

- `free` requires the allocator and pointer only.
- With a valid allocator, `free(NULL)` returns `CDS_OK` without invoking the callback or printing anything.
- A `NULL` or incomplete allocator is invalid, even when the allocation pointer is `NULL`.
- A successful non-NULL `free` ends the caller's right to use the allocation, even when the arena does not physically reclaim it.
- A custom free callback reporting failure must leave the allocation valid.
- Except for the explicitly supported NULL cases, callers must supply live pointers returned by the same allocator instance (or its valid equivalent), with accurate original sizes and alignments. Passing unrelated, dangling or already freed pointers, or incorrect original allocation metadata, violates the contract and is not guaranteed to be detected.

No allocation table, pointer-ownership scan or double-free detection is required. This follows the caller-responsibility model of C.

### 3.6 Allocator ownership and selection

Selection is always explicit. Passing a `NULL` allocator never selects a default implicitly.

`cds_allocator_default()` returns a pointer to a permanent, read-only heap allocator instance, shared by callers. An arena exposes a read-only pointer to its own embedded allocator interface through `cds_arena_get_allocator()`.

Future CDS containers store a borrowed `const cds_allocator_t *`, not a copy. The allocator interface and its context must remain valid and unmodified throughout the container's use. Containers do not own or destroy the allocator itself. An arena's reset or destruction invalidates its allocations; consumers must finish using and destroy dependent containers before either operation. Custom allocator lifetime is the user's responsibility.

## 4. Default heap allocator

The default heap allocator provides general-purpose allocation and individual reclamation using the C standard library.

| Callback | Implementation |
| --- | --- |
| `alloc` | `malloc(size)` |
| `realloc` | `realloc(ptr, new_size)` |
| `free` | `free(ptr)` followed by `CDS_OK` |

Because the common interface restricts alignment to fundamental alignment, standard `malloc` and `realloc` provide sufficient alignment. No manual over-allocation or extended-alignment implementation is required. The heap resize callback does not need `old_size`, but accepts it to conform to the common interface.

Only the heap backend should directly call the C standard library allocation functions in this subsystem. The arena uses the common interface with the default allocator. A failed `realloc` must never overwrite the caller's original pointer; the API returns a separate result instead.

## 5. Arena allocator

An arena is an opaque, heap-allocated object that owns one or more backing blocks. Each block contains a contiguous memory region and an offset that marks the end of its reserved bytes. Individual allocations have no headers or free-list entries.

```text
Arena
├── Initial block (fixed size once created)
│   ├── Allocation A
│   ├── Alignment padding
│   ├── Allocation B
│   └── Unused tail
└── Growth block (fixed size once created; current block)
    ├── Allocation C
    └── Available tail
```

Block capacities may differ. Each allocation must fit entirely inside a single block. Existing backing buffers are never resized or moved, so growth does not invalidate existing pointers. The arena itself may grow by linking new blocks.

### 5.1 Public arena API

The following declarations belong in `include/cds/arena.h`.

```c
typedef struct cds_arena cds_arena_t;

typedef struct {
    size_t capacity;
    bool auto_grow;
    size_t growth_increment;
    size_t max_capacity;
} cds_arena_config_t;

typedef struct {
    cds_status_t status;
    cds_arena_t *ptr;
} cds_arena_result_t;

cds_arena_result_t cds_arena_create(
    const cds_arena_config_t *config
);
cds_status_t cds_arena_destroy(cds_arena_t *arena);
cds_status_t cds_arena_reset(cds_arena_t *arena);

const cds_allocator_t *cds_arena_get_allocator(
    const cds_arena_t *arena
);

size_t cds_arena_capacity(const cds_arena_t *arena);
size_t cds_arena_used(const cds_arena_t *arena);
size_t cds_arena_remaining(const cds_arena_t *arena);
size_t cds_arena_block_count(const cds_arena_t *arena);
```

All allocation operations use `cds_allocator_*` with the arena's allocator. There are no duplicate public `cds_arena_alloc`, `cds_arena_realloc` or `cds_arena_free` functions.

### 5.2 Configuration and creation

All capacities and sizes are expressed in bytes. Examples use MiB (1 MiB = 1,048,576 bytes) rather than ambiguous MB units. Convenience unit helpers may be used if the core already provides safe ones; unchecked conversion of arbitrary runtime values is not required.

| Configuration member | Meaning | Default when omitted |
| --- | --- | --- |
| `capacity` | Initial block capacity; must be nonzero | Invalid if zero |
| `auto_grow` | Allow new blocks to be allocated when needed | `false` |
| `growth_increment` | Preferred size of subsequent blocks | Initial capacity if zero |
| `max_capacity` | Maximum total backing-buffer capacity | No configured limit if zero |

A NULL configuration, zero capacity or nonzero maximum below initial capacity returns an invalid argument error. When growth is disabled, the growth increment is ignored, but a nonzero maximum must still not be smaller than the initial capacity.

Creation allocates the private arena object and its initial block, copies the configuration values, initialises counters and embeds the allocator interface with `context` pointing to the arena. The caller need not retain the configuration object. Creation returns `CDS_OK` and a non-NULL arena pointer on success; otherwise it returns an error and `NULL`, releasing every resource acquired during the attempt.

### 5.3 Bump allocation

Each backing buffer comes from the default heap allocator and has fundamental alignment. A private block descriptor stores its buffer, capacity, offset and next-block link. The arena maintains its initial block and current block pointers, configuration and statistics. It may also retain the latest allocation's address and logical size to support safe in-place resizing; no per-allocation records are required.

For a validated nonzero `size` and `alignment`:

```text
padding = (alignment - (offset % alignment)) % alignment
remaining = capacity - offset

if padding > remaining or size > remaining - padding:
    request a new block (if growth is enabled)
else:
    start = offset + padding
    result = buffer + start
    offset = start + size
    return result
```

The formula is valid because the buffer base meets the maximum supported alignment. The implementation must validate the alignment before performing modulo, maintain `offset <= capacity`, and check capacity and arithmetic before changing state or forming an out-of-range pointer.

Padding bytes are skipped, not written. For example, with an aligned buffer base and typical 4-byte integers:

```text
Offset:  0  1  2  3  4  5  6  7  8
         C  -  -  -  I  I  I  I  .
         ^           ^           ^
         char        int         next offset
```

The allocator returns the starting address as a `void *`. The caller converts it to the intended pointer type and accesses the object normally. The arena performs no type lookup or object retrieval.

### 5.4 Growth policy

Allocation considers only the current block. Previous blocks are not searched, even if they contain enough unused tail space. This keeps the non-growing allocation path O(1).

If a request cannot fit in the current block:

1. If `auto_grow` is false, return an allocation failure.
2. Determine the preferred block size as the larger of the effective growth increment and the requested allocation size. A new block starts at offset zero and its buffer is fundamentally aligned, so no initial padding is required with the chosen backing layout.
3. If a maximum capacity is configured, cap the preferred size at the remaining budget (`max_capacity - total_capacity`). If the resulting block cannot fit the request, return an allocation failure.
4. Check size arithmetic, total capacity and metadata calculations for overflow before allocation. An unlimited arena still cannot exceed the representable range of `size_t` or the memory available from the heap.
5. Allocate and initialise the new block completely before linking it, updating counters or switching the current block. If any backing allocation fails, release temporary resources and leave the arena unchanged.
6. Allocate from the new block and return its aligned address.

Example: an arena with 64 MiB initial capacity and 16 MiB growth increments normally adds 16 MiB blocks. A single 40 MiB request that cannot fit the current block can create a 40 MiB block instead. If the maximum capacity leaves only 12 MiB of budget and the request is 8 MiB, a 12 MiB block is allowed.

The configured maximum and capacity statistics measure backing-buffer bytes, not the private arena object, descriptors or the system allocator's bookkeeping. They are not limits on process RSS or physical memory consumption.

### 5.5 Arena reallocation

The common wrapper rejects invalid arguments and handles the equal-size case. The arena callback uses the following policy for valid non-equal requests.

| Situation | Behaviour |
| --- | --- |
| Grow latest allocation in current block, sufficient tail space | Extend offset; return same address |
| Grow any earlier allocation, or latest cannot grow in place | Allocate new space, copy `old_size` bytes, return new address |
| Shrink latest allocation in current block | Reduce offset by `old_size - new_size`; return same address |
| Shrink any earlier allocation | Return same address; unreclaimed suffix remains reserved until reset |

A successful moved reallocation leaves the old region physically reserved until reset but logically invalidates the old allocation. The new region must preserve the original alignment. In-place operations preserve alignment automatically because the starting address does not change.

For the in-place optimisation, track only the latest allocation in the current block (for example, its pointer and logical size). Do not subtract or order pointers from unrelated backing blocks to determine ownership. Update the latest-allocation state when allocating, resizing or resetting as needed. If an allocation cannot grow in place, use the regular arena allocation path; copy only after successful allocation. Failure must preserve all existing allocations, offsets, block links and statistics.

### 5.6 Free, reset and destroy

**Free:** an individual arena free is a successful no-op with respect to reserved storage. It never rewinds the offset, releases a block or makes a hole reusable. The caller must nevertheless stop using the freed pointer.

**Reset:** reject NULL; otherwise release all growth blocks to the heap, reset the initial block's offset and latest-allocation state, restore the initial block as current and restore the initial capacity and block count. Reset does not erase retained bytes. Every previous allocation is invalidated, including allocations in the retained block. The arena and its embedded allocator remain usable for new allocations.

**Destroy:** reject NULL; otherwise release all backing buffers, block descriptors and the arena object itself. All allocations and the arena's embedded allocator pointer become invalid. The function cannot clear other copies of the arena pointer. The caller should set its own pointer to NULL after successful destruction. Double destruction or use after destruction is a caller error.

Reset and destroy iterate over the blocks they release. They are not constant-time for growing arenas.

### 5.7 Arena statistics

| Function | Meaning |
| --- | --- |
| `cds_arena_capacity` | Sum of all backing-buffer capacities in bytes |
| `cds_arena_used` | Sum of block offsets in bytes, including padding and unreclaimed regions |
| `cds_arena_remaining` | Raw unused tail bytes in the current block, before alignment padding |
| `cds_arena_block_count` | Number of reserved blocks, including the initial block |

Statistics describe reserved arena storage, not live object sizes. The unused tails of earlier blocks are included in total capacity but are not available to the current-block-only allocation policy. Consequently, `capacity - used` may exceed `remaining`. A request may need padding and cannot span multiple blocks, so `remaining` is not a guarantee that every request of that size succeeds.

After creation or reset: capacity equals the initial capacity, used is zero, remaining equals initial capacity and block count is one. Individual free does not change these figures. Growth and successful in-place resizing update them consistently; failure leaves them unchanged.

For the initial API, propose returning zero from statistics queries given NULL and returning NULL from `cds_arena_get_allocator(NULL)`. This is a small accessor-policy decision for implementation review; all status-returning arena lifecycle functions reject NULL. Non-NULL stale handles are never valid. Prefer O(1) queries using aggregate counters maintained with checked arithmetic.

### 5.8 Thread safety and complexity

The arena is not internally synchronised. Concurrent use of a shared arena requires caller-provided synchronisation, including statistics queries, resets and destruction when concurrent mutation is possible. Distinct arenas may be used independently. No new thread-safety guarantee is imposed on custom allocator implementations.

| Arena operation | Complexity |
| --- | --- |
| Allocation in current block | O(1) |
| Allocation requiring growth | One new block; underlying heap cost not bounded here |
| Individual free | O(1) |
| In-place resize | O(1) |
| Resize with copy | O(old_size) plus allocation cost |
| Zero-initialised allocation | O(requested bytes) plus allocation cost |
| Reset / destroy | O(number of blocks released), plus heap costs |
| Statistics | O(1) target |

These are algorithmic expectations, not measured performance claims.

## 6. Example usage

The examples assume the proposed public headers and signatures have been implemented. They demonstrate explicit selection, error handling and lifetime management.

```c
#include <stddef.h>
#include <stdbool.h>
#include <allocator.h>
#include <cds/arena.h>

cds_status_t example(void)
{
    const cds_allocator_t *heap = cds_allocator_default();
    cds_alloc_result_t h = cds_allocator_alloc(heap, sizeof(int));
    if (h.status != CDS_OK) {
        return h.status;
    }
    int *number = h.ptr;
    *number = 42;
    cds_status_t status = cds_allocator_free(heap, number);
    if (status != CDS_OK) {
        return status;
    }

    const cds_arena_config_t config = {
        .capacity = (size_t)64 * 1024 * 1024,
        .auto_grow = true,
        .growth_increment = (size_t)16 * 1024 * 1024,
        .max_capacity = (size_t)256 * 1024 * 1024
    };
    cds_arena_result_t created = cds_arena_create(&config);
    if (created.status != CDS_OK) {
        return created.status;
    }
    cds_arena_t *arena = created.ptr;
    const cds_allocator_t *allocator = cds_arena_get_allocator(arena);

    cds_alloc_result_t r = cds_allocator_calloc_aligned(
        allocator, 10, sizeof(int), _Alignof(int)
    );
    if (r.status != CDS_OK) {
        cds_arena_destroy(arena);
        return r.status;
    }
    int *values = r.ptr;
    values[0] = 42;

    cds_alloc_result_t resized = cds_allocator_realloc_aligned(
        allocator, values, 10 * sizeof(int), 20 * sizeof(int),
        _Alignof(int)
    );
    if (resized.status == CDS_OK) {
        values = resized.ptr;
        values[19] = 7;
    }
    /* If resize failed, values still refers to the original allocation. */

    status = resized.status;
    cds_status_t cleanup = cds_arena_destroy(arena);
    return status == CDS_OK ? cleanup : status;
}
```

This example uses sizes representable on typical 32-bit and 64-bit targets. General runtime conversions from MiB to bytes must be checked for overflow. The arena is destroyed only after its consumers have finished using it.

## 7. Verification and testing

Use Unity and CTest, following the repository's existing build conventions. Register memory tests by module, run normal builds and AddressSanitizer/UndefinedBehaviorSanitizer builds, and keep test dependencies outside the runtime library.

### Common interface

Use a small mock allocator to verify callback dispatch, context forwarding, default alignment, explicit alignment, result propagation and validation before dispatch. Verify that `calloc` checks multiplication and zeroes exactly the requested bytes, that failed resizing preserves existing data and that successful no-op cases do not dispatch callbacks unnecessarily.

### Heap allocator

Exercise allocation, zero-initialisation, resizing and free through the common API. Test all supported fundamental alignments, multiple simultaneous allocations, prefix preservation and cleanup. Do not assume the standard heap resize always moves or always stays in place.

### Arena allocator

Use small capacities for deterministic boundary tests. Exercise exact fits, padding, non-overlap, exhaustion, optional growth, variable-sized blocks, capped growth, current-block-only behaviour, pointer stability, both resizing paths, logical free, reset, destroy and statistics. Confirm that reset restores the initial capacity and permits reuse without relying on stale pointer access or unspecified memory contents.

### Failure-path verification

Use a test-only mock or private test seam to simulate heap failures during arena creation and growth, including failures after earlier backing allocations succeed. Verify cleanup, state preservation and subsequent usability. Simulate standard heap allocation/reallocation failures in an isolated test target where practical. Do not use huge allocations as the only test for failure; OS overcommit and allocator behaviour make this nondeterministic. No public custom arena backing allocator or production fault-injection feature is needed.

Do not deliberately execute caller-contract violations such as double frees or stale-pointer dereferences in ordinary correctness tests. Sanitizers supplement the tests but do not prove that every possible allocation or lifetime error has been detected.

Example test commands, subject to the repository's configured build directory and CTest naming:

```sh
ctest --test-dir build --output-on-failure
ctest --test-dir build -R memory --output-on-failure
```

## 8. Implementation order

1. Verify the existing core status codes, checked arithmetic, alignment utilities, style and CMake setup; add only missing prerequisites required by this subsystem.
2. Define the public headers and allocator contracts.
3. Implement common wrappers and mock-allocator tests.
4. Implement the default heap allocator and its tests.
5. Implement arena creation, block management and bump allocation; then growth and statistics.
6. Implement arena resize, logical free, reset and destroy, including failure cleanup and tests.
7. Integrate and run CTest and sanitizer builds; review the documentation and public API.

Develop tests alongside their associated functions. Keep performance benchmarks separate and defer unsupported optimisations until measurements or actual workloads justify them.

## 9. Follow-up work

After the allocator subsystem is implemented and verified, introduce reusable storage primitives and then data structures using borrowed allocator pointers. A separate benchmark can compare heap and arena allocation with equivalent workloads in optimised builds without sanitizers. Specialised allocators, extended alignment and additional instrumentation should be introduced only when justified by real requirements.
