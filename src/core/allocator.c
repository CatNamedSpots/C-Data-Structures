#include "allocator.h"

#include <stdlib.h>
#include <string.h>

static cds_bool_t allocator_is_valid(const cds_allocator_t *allocator)
{
    return allocator != NULL && allocator->alloc != NULL &&
           allocator->realloc != NULL && allocator->free != NULL;
}

static cds_bool_t alignment_is_valid(cds_size_t alignment)
{
    return alignment > 0 && alignment <= _Alignof(max_align_t) &&
           (alignment & (alignment - 1)) == 0;
}

static cds_alloc_result_t heap_result(void *ptr)
{
    return (cds_alloc_result_t){
        .status = ptr == NULL ? CDS_ERROR_OUT_OF_MEMORY : CDS_OK,
        .ptr = ptr
    };
}

static cds_alloc_result_t heap_alloc(
    void *context, cds_size_t size, cds_size_t alignment
)
{
    (void)context;
    (void)alignment;
    return heap_result(malloc(size));
}

static cds_alloc_result_t heap_realloc(
    void *context, void *ptr, cds_size_t old_size,
    cds_size_t new_size, cds_size_t alignment
)
{
    (void)context;
    (void)old_size;
    (void)alignment;
    return heap_result(realloc(ptr, new_size));
}

static cds_status_t heap_free(void *context, void *ptr)
{
    (void)context;
    free(ptr);
    return CDS_OK;
}

const cds_allocator_t *cds_allocator_default(void)
{
    static const cds_allocator_t heap = {
        .context = NULL,
        .alloc = heap_alloc,
        .realloc = heap_realloc,
        .free = heap_free
    };

    return &heap;
}

cds_alloc_result_t cds_allocator_alloc(
    const cds_allocator_t *allocator, cds_size_t size
)
{
    return cds_allocator_alloc_aligned(allocator, size, _Alignof(max_align_t));
}

cds_alloc_result_t cds_allocator_alloc_aligned(
    const cds_allocator_t *allocator, cds_size_t size, cds_size_t alignment
)
{
    if (!allocator_is_valid(allocator) || size == 0 ||
        !alignment_is_valid(alignment)) {
        return (cds_alloc_result_t){CDS_ERROR_INVALID_ARGUMENT, NULL};
    }

    return allocator->alloc(allocator->context, size, alignment);
}

cds_alloc_result_t cds_allocator_calloc(
    const cds_allocator_t *allocator, cds_size_t count, cds_size_t element_size
)
{
    return cds_allocator_calloc_aligned(
        allocator, count, element_size, _Alignof(max_align_t)
    );
}

cds_alloc_result_t cds_allocator_calloc_aligned(
    const cds_allocator_t *allocator, cds_size_t count,
    cds_size_t element_size, cds_size_t alignment
)
{
    if (!allocator_is_valid(allocator) || !alignment_is_valid(alignment) ||
        count == 0 || element_size == 0) {
        return (cds_alloc_result_t){CDS_ERROR_INVALID_ARGUMENT, NULL};
    }

    if (count > SIZE_MAX / element_size) {
        return (cds_alloc_result_t){CDS_ERROR_OVERFLOW, NULL};
    }

    cds_size_t size = count * element_size;
    cds_alloc_result_t result = allocator->alloc(allocator->context, size, alignment);
    if (result.status == CDS_OK) {
        memset(result.ptr, 0, size);
    }

    return result;
}

cds_alloc_result_t cds_allocator_realloc(
    const cds_allocator_t *allocator, void *ptr,
    cds_size_t old_size, cds_size_t new_size
)
{
    return cds_allocator_realloc_aligned(
        allocator, ptr, old_size, new_size, _Alignof(max_align_t)
    );
}

cds_alloc_result_t cds_allocator_realloc_aligned(
    const cds_allocator_t *allocator, void *ptr,
    cds_size_t old_size, cds_size_t new_size, cds_size_t alignment
)
{
    if (!allocator_is_valid(allocator) || !alignment_is_valid(alignment) ||
        ptr == NULL || old_size == 0 || new_size == 0) {
        return (cds_alloc_result_t){CDS_ERROR_INVALID_ARGUMENT, NULL};
    }

    if (old_size == new_size) {
        return (cds_alloc_result_t){CDS_OK, ptr};
    }

    return allocator->realloc(allocator->context, ptr, old_size, new_size, alignment);
}

cds_status_t cds_allocator_free(const cds_allocator_t *allocator, void *ptr)
{
    if (!allocator_is_valid(allocator)) {
        return CDS_ERROR_INVALID_ARGUMENT;
    }

    if (ptr == NULL) {
        return CDS_OK;
    }

    return allocator->free(allocator->context, ptr);
}
