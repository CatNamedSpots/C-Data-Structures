#include "allocator.h"

#include <stdio.h>
#include <stdlib.h>

typedef struct {
    const cds_allocator_t *backing;
    cds_size_t live_allocations;
} counting_context_t;

static cds_alloc_result_t counting_alloc(void *context, cds_size_t size, cds_size_t alignment)
{
    counting_context_t *state = context;
    cds_alloc_result_t result = cds_allocator_alloc_aligned(state->backing, size, alignment);
    if (result.status == CDS_OK) {
        state->live_allocations++;
    }
    return result;
}

static cds_alloc_result_t counting_realloc(
    void *context, void *ptr, cds_size_t old_size,
    cds_size_t new_size, cds_size_t alignment
)
{
    counting_context_t *state = context;
    return cds_allocator_realloc_aligned(state->backing, ptr, old_size, new_size, alignment);
}

static cds_status_t counting_free(void *context, void *ptr)
{
    counting_context_t *state = context;
    cds_status_t status = cds_allocator_free(state->backing, ptr);
    if (status == CDS_OK) {
        state->live_allocations--;
    }
    return status;
}

int main(void)
{
    /* The context and interface stay in scope until the allocation is released. */
    counting_context_t state = {.backing = cds_allocator_default()};
    const cds_allocator_t allocator = {
        .context = &state,
        .alloc = counting_alloc,
        .realloc = counting_realloc,
        .free = counting_free
    };

    cds_alloc_result_t result = cds_allocator_alloc(&allocator, sizeof(int));
    if (result.status != CDS_OK) {
        fprintf(stderr, "%s\n", cds_status_string(result.status));
        return EXIT_FAILURE;
    }

    int *value = result.ptr;
    *value = 42;
    printf("Value %d, live allocations %zu\n", *value, state.live_allocations);
    cds_status_t status = cds_allocator_free(&allocator, value);
    if (status != CDS_OK) {
        fprintf(stderr, "%s\n", cds_status_string(status));
        return EXIT_FAILURE;
    }
    printf("Live allocations after free %zu\n", state.live_allocations);
    return EXIT_SUCCESS;
}
