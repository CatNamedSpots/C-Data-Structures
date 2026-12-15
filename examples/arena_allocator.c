#include "cds/arena.h"

#include <stdio.h>
#include <stdlib.h>

static cds_status_t use_arena(cds_arena_t *arena)
{
    const cds_allocator_t *allocator = cds_arena_get_allocator(arena);

    cds_alloc_result_t first = cds_allocator_alloc_aligned(
        allocator, sizeof(int), _Alignof(int)
    );
    if (first.status != CDS_OK) {
        return first.status;
    }
    int *id = first.ptr;
    *id = 42;

    /* The initial block is full, so this allocation adds a growth block. */
    cds_alloc_result_t batch = cds_allocator_calloc(allocator, 4, sizeof(int));
    if (batch.status != CDS_OK) {
        return batch.status;
    }
    int *values = batch.ptr;
    values[0] = *id;
    printf("Value %d across %zu blocks\n", values[0], cds_arena_block_count(arena));

    cds_status_t status = cds_arena_reset(arena);
    if (status != CDS_OK) {
        return status;
    }

    /* Reset invalidates id and values. The borrowed allocator can be reused. */
    cds_alloc_result_t next = cds_allocator_alloc(allocator, sizeof(int));
    if (next.status != CDS_OK) {
        return next.status;
    }
    int *new_id = next.ptr;
    *new_id = 7;
    printf("Value %d after reset to %zu block\n", *new_id, cds_arena_block_count(arena));
    return CDS_OK;
}

int main(void)
{
    const cds_arena_config_t config = {
        .capacity = sizeof(int),
        .auto_grow = true
    };
    cds_arena_result_t created = cds_arena_create(&config);
    if (created.status != CDS_OK) {
        fprintf(stderr, "%s\n", cds_status_string(created.status));
        return EXIT_FAILURE;
    }

    cds_status_t status = use_arena(created.ptr);
    cds_status_t cleanup = cds_arena_destroy(created.ptr);
    if (status == CDS_OK) {
        status = cleanup;
    }
    if (status != CDS_OK) {
        fprintf(stderr, "%s\n", cds_status_string(status));
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
