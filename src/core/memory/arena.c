#include "cds/arena.h"

#include <string.h>

typedef struct arena_block {
    struct arena_block *next;
    cds_byte_t *buffer;
    cds_size_t capacity;
    cds_size_t offset;
} arena_block_t;

struct cds_arena {
    cds_allocator_t allocator;
    cds_arena_config_t config;
    arena_block_t *initial;
    arena_block_t *current;
    void *latest;
    cds_size_t capacity;
    cds_size_t used;
    cds_size_t block_count;
};

static cds_alloc_result_t create_block(cds_size_t capacity)
{
    const cds_allocator_t *heap = cds_allocator_default();
    cds_alloc_result_t descriptor = cds_allocator_alloc(heap, sizeof(arena_block_t));
    if (descriptor.status != CDS_OK) {
        return descriptor;
    }

    cds_alloc_result_t buffer = cds_allocator_alloc(heap, capacity);
    if (buffer.status != CDS_OK) {
        cds_allocator_free(heap, descriptor.ptr);
        return buffer;
    }

    arena_block_t *block = descriptor.ptr;
    *block = (arena_block_t){.buffer = buffer.ptr, .capacity = capacity};
    return descriptor;
}

static void release_blocks(arena_block_t *block)
{
    const cds_allocator_t *heap = cds_allocator_default();
    while (block != NULL) {
        arena_block_t *next = block->next;
        cds_allocator_free(heap, block->buffer);
        cds_allocator_free(heap, block);
        block = next;
    }
}

static cds_status_t grow_arena(cds_arena_t *arena, cds_size_t size)
{
    if (!arena->config.auto_grow) {
        return CDS_ERROR_OUT_OF_MEMORY;
    }

    cds_size_t capacity = arena->config.growth_increment;

    // Ensure the new block can accommodate the requested allocation
    if (capacity < size) {
        capacity = size;
    }

    if (arena->config.max_capacity != 0) {
        cds_size_t budget = arena->config.max_capacity - arena->capacity;
        if (size > budget) {
            return CDS_ERROR_OUT_OF_MEMORY;
        }
        if (capacity > budget) {
            capacity = budget;
        }
    }

    if (capacity > SIZE_MAX - arena->capacity) {
        return CDS_ERROR_OVERFLOW;
    }

    cds_alloc_result_t result = create_block(capacity);
    if (result.status != CDS_OK) {
        return result.status;
    }

    arena->current->next = result.ptr;
    arena->current = result.ptr;
    arena->capacity += capacity;
    /* Each block contributes at least one byte to the checked total capacity. */
    arena->block_count++;
    return CDS_OK;
}

static cds_alloc_result_t arena_alloc(void *context, cds_size_t size, cds_size_t alignment)
{
    cds_arena_t *arena = context;
    arena_block_t *block = arena->current;
    cds_size_t padding = (alignment - block->offset % alignment) % alignment;
    cds_size_t remaining = block->capacity - block->offset;

    if (padding > remaining || size > remaining - padding) {
        cds_status_t status = grow_arena(arena, size);
        if (status != CDS_OK) {
            return (cds_alloc_result_t){status, NULL};
        }

        block = arena->current;
        padding = 0;
    }

    void *ptr = block->buffer + (block->offset + padding);
    cds_size_t reserved = padding + size;
    block->offset += reserved;
    /* The sum of block offsets is bounded by the checked total capacity. */
    arena->used += reserved;
    arena->latest = ptr;
    return (cds_alloc_result_t){CDS_OK, ptr};
}

static cds_alloc_result_t arena_realloc(
    void *context, void *ptr, cds_size_t old_size,
    cds_size_t new_size, cds_size_t alignment
)
{
    cds_arena_t *arena = context;
    arena_block_t *block = arena->current;

    if (new_size < old_size) {
        if (ptr == arena->latest) {
            cds_size_t released = old_size - new_size;
            block->offset -= released;
            arena->used -= released;
        }
        return (cds_alloc_result_t){CDS_OK, ptr};
    }

    cds_size_t extra = new_size - old_size;
    if (ptr == arena->latest && extra <= block->capacity - block->offset) {
        block->offset += extra;
        arena->used += extra;
        return (cds_alloc_result_t){CDS_OK, ptr};
    }

    cds_alloc_result_t result = arena_alloc(arena, new_size, alignment);
    if (result.status == CDS_OK) {
        memcpy(result.ptr, ptr, old_size);
    }
    return result;
}

static cds_status_t arena_free(void *context, void *ptr)
{
    cds_arena_t *arena = context;
    if (ptr == arena->latest) {
        arena->latest = NULL;
    }
    return CDS_OK;
}

cds_arena_result_t cds_arena_create(const cds_arena_config_t *config)
{
    if (config == NULL || config->capacity == 0 ||
        (config->max_capacity != 0 && config->max_capacity < config->capacity)) {
        return (cds_arena_result_t){CDS_ERROR_INVALID_ARGUMENT, NULL};
    }

    const cds_allocator_t *heap = cds_allocator_default();
    cds_alloc_result_t object = cds_allocator_alloc(heap, sizeof(cds_arena_t));
    if (object.status != CDS_OK) {
        return (cds_arena_result_t){object.status, NULL};
    }

    cds_alloc_result_t initial = create_block(config->capacity);
    if (initial.status != CDS_OK) {
        cds_allocator_free(heap, object.ptr);
        return (cds_arena_result_t){initial.status, NULL};
    }

    cds_arena_t *arena = object.ptr;
    *arena = (cds_arena_t){
        .allocator = {arena, arena_alloc, arena_realloc, arena_free},
        .config = *config,
        .initial = initial.ptr,
        .current = initial.ptr,
        .capacity = config->capacity,
        .block_count = 1
    };
    if (arena->config.growth_increment == 0) {
        arena->config.growth_increment = config->capacity;
    }

    return (cds_arena_result_t){CDS_OK, arena};
}

cds_status_t cds_arena_reset(cds_arena_t *arena)
{
    if (arena == NULL) {
        return CDS_ERROR_INVALID_ARGUMENT;
    }

    arena_block_t *initial = arena->initial;
    release_blocks(initial->next);
    initial->next = NULL;
    initial->offset = 0;
    arena->current = initial;
    arena->latest = NULL;
    arena->capacity = initial->capacity;
    arena->used = 0;
    arena->block_count = 1;
    return CDS_OK;
}

cds_status_t cds_arena_destroy(cds_arena_t *arena)
{
    if (arena == NULL) {
        return CDS_ERROR_INVALID_ARGUMENT;
    }

    release_blocks(arena->initial);
    return cds_allocator_free(cds_allocator_default(), arena);
}

const cds_allocator_t *cds_arena_get_allocator(const cds_arena_t *arena)
{
    return arena == NULL ? NULL : &arena->allocator;
}

cds_size_t cds_arena_capacity(const cds_arena_t *arena)
{
    return arena == NULL ? 0 : arena->capacity;
}

cds_size_t cds_arena_used(const cds_arena_t *arena)
{
    return arena == NULL ? 0 : arena->used;
}

cds_size_t cds_arena_remaining(const cds_arena_t *arena)
{
    return arena == NULL ? 0 : arena->current->capacity - arena->current->offset;
}

cds_size_t cds_arena_block_count(const cds_arena_t *arena)
{
    return arena == NULL ? 0 : arena->block_count;
}
