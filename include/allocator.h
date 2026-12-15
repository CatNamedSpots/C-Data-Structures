#ifndef CDS_ALLOCATOR_H_
#define CDS_ALLOCATOR_H_

#include "status.h"
#include "types.h"

typedef struct {
    cds_status_t status;
    void *ptr;
} cds_alloc_result_t;

typedef cds_alloc_result_t (*cds_alloc_fn)(
    void *context,
    cds_size_t size,
    cds_size_t alignment
);

typedef cds_alloc_result_t (*cds_realloc_fn)(
    void *context,
    void *ptr,
    cds_size_t old_size,
    cds_size_t new_size,
    cds_size_t alignment
);

typedef cds_status_t (*cds_free_fn)(
    void *context,
    void *ptr
);

typedef struct {
    void *context;

    cds_alloc_fn alloc;
    cds_realloc_fn realloc;
    cds_free_fn free;
} cds_allocator_t;

const cds_allocator_t *cds_allocator_default(void);

cds_alloc_result_t cds_allocator_alloc(
    const cds_allocator_t *allocator, cds_size_t size
);

cds_alloc_result_t cds_allocator_alloc_aligned(
    const cds_allocator_t *allocator, cds_size_t size, cds_size_t alignment
);

cds_alloc_result_t cds_allocator_calloc(
    const cds_allocator_t *allocator, cds_size_t count, cds_size_t element_size
);

cds_alloc_result_t cds_allocator_calloc_aligned(
    const cds_allocator_t *allocator, cds_size_t count,
    cds_size_t element_size, cds_size_t alignment
);

cds_alloc_result_t cds_allocator_realloc(
    const cds_allocator_t *allocator, void *ptr,
    cds_size_t old_size, cds_size_t new_size
);

cds_alloc_result_t cds_allocator_realloc_aligned(
    const cds_allocator_t *allocator, void *ptr,
    cds_size_t old_size, cds_size_t new_size, cds_size_t alignment
);

cds_status_t cds_allocator_free(const cds_allocator_t *allocator, void *ptr);

#endif
