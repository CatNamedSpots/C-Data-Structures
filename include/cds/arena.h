#ifndef CDS_ARENA_H
#define CDS_ARENA_H

#include "../allocator.h"

typedef struct cds_arena cds_arena_t;

typedef struct {
    cds_size_t capacity;
    cds_bool_t auto_grow;
    cds_size_t growth_increment;
    cds_size_t max_capacity;
} cds_arena_config_t;

typedef struct {
    cds_status_t status;
    cds_arena_t *ptr;
} cds_arena_result_t;

/* Copies config. A zero increment uses capacity, and a zero maximum is unlimited. */
cds_arena_result_t cds_arena_create(const cds_arena_config_t *config);

/* Both invalidate all allocations. Reset retains the initial block. */
cds_status_t cds_arena_reset(cds_arena_t *arena);
cds_status_t cds_arena_destroy(cds_arena_t *arena);

/* Borrowed until destroy. Returns NULL for a NULL arena. */
const cds_allocator_t *cds_arena_get_allocator(const cds_arena_t *arena);

/* All statistics return zero for a NULL arena. Used includes alignment padding. */
cds_size_t cds_arena_capacity(const cds_arena_t *arena);
cds_size_t cds_arena_used(const cds_arena_t *arena);
cds_size_t cds_arena_remaining(const cds_arena_t *arena);
cds_size_t cds_arena_block_count(const cds_arena_t *arena);

#endif
