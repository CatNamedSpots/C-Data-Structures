#ifndef CDS_ARENA_H
#define CDS_ARENA_H

#include "allocator.h"

/**
 * @brief Opaque owner of fixed or growing bump-allocation storage.
 *
 * Each allocation occupies one block. Growth uses only the current block or
 * adds a new one without moving earlier blocks. Individual frees end the
 * allocation lifetime without reclaiming space. The latest live allocation
 * can be resized in place when it fits. A moved resize leaves its former
 * region reserved until reset or destruction.
 *
 * The arena has no internal synchronisation. Callers must synchronise shared
 * access when concurrent mutation is possible, including statistics queries.
 */
typedef struct cds_arena cds_arena_t;

/** @brief Initial storage and optional growth policy, measured in bytes. */
typedef struct {
    cds_size_t capacity;         /**< Nonzero initial backing-buffer capacity. */
    cds_bool_t auto_grow;        /**< Permit new blocks when the current one cannot fit. */
    cds_size_t growth_increment; /**< Preferred block size for growth. Zero uses capacity. */
    cds_size_t max_capacity;     /**< Total backing-buffer limit. Zero means no configured limit. */
} cds_arena_config_t;

/** @brief Arena creation result. No resources are transferred on failure. */
typedef struct {
    cds_status_t status; /**< CDS_OK, CDS_ERROR_INVALID_ARGUMENT or CDS_ERROR_OUT_OF_MEMORY. */
    cds_arena_t *ptr;    /**< Owned non-NULL arena on success, NULL on failure. */
} cds_arena_result_t;

/**
 * @brief Create an arena and reserve its initial block.
 * @param config Non-NULL configuration, copied by the arena. Capacity must be
 *        positive and a nonzero maximum must be at least that large. The
 *        growth increment is ignored when auto_grow is false.
 * @return Owned arena to release with cds_arena_destroy(), or NULL with
 *         CDS_ERROR_INVALID_ARGUMENT for invalid configuration or
 *         CDS_ERROR_OUT_OF_MEMORY if backing allocation fails.
 */
cds_arena_result_t cds_arena_create(const cds_arena_config_t *config);

/**
 * @brief Invalidate all allocations and release the growth blocks.
 *
 * The initial block is retained without erasing its bytes. The borrowed
 * allocator remains usable. Used bytes become zero and block count becomes one.
 * @param arena Live arena to reset.
 * @return CDS_OK on reset or CDS_ERROR_INVALID_ARGUMENT for NULL.
 */
cds_status_t cds_arena_reset(cds_arena_t *arena);

/**
 * @brief Release all arena storage and invalidate its allocations and allocator.
 * @param arena Live arena to destroy.
 * @return CDS_OK on destruction or CDS_ERROR_INVALID_ARGUMENT for NULL.
 */
cds_status_t cds_arena_destroy(cds_arena_t *arena);

/**
 * @brief Borrow the arena's allocator for use with the common allocation wrappers.
 *
 * Allocation observes the requested fundamental alignment. Exhaustion or a
 * failed backing allocation returns CDS_ERROR_OUT_OF_MEMORY. Growth beyond
 * representable capacity returns CDS_ERROR_OVERFLOW. Failed requests leave
 * existing allocations and arena statistics unchanged.
 * @param arena Live arena, or NULL.
 * @return Stable read-only allocator valid until destruction, or NULL for NULL.
 */
const cds_allocator_t *cds_arena_get_allocator(const cds_arena_t *arena);

/**
 * @brief Query total backing-buffer capacity, excluding allocator metadata.
 * @param arena Live arena, or NULL.
 * @return Sum of block capacities in bytes, or zero for NULL.
 */
cds_size_t cds_arena_capacity(const cds_arena_t *arena);

/**
 * @brief Query bytes reserved by bump allocation, including padding and unreclaimed regions.
 * @param arena Live arena, or NULL.
 * @return Sum of block offsets in bytes, or zero for NULL.
 */
cds_size_t cds_arena_used(const cds_arena_t *arena);

/**
 * @brief Query unused tail bytes in the current block before alignment padding.
 * @param arena Live arena, or NULL.
 * @return Raw tail size in bytes, or zero for NULL. Alignment can reduce usable space.
 */
cds_size_t cds_arena_remaining(const cds_arena_t *arena);

/**
 * @brief Query the number of reserved backing blocks, including the initial block.
 * @param arena Live arena, or NULL.
 * @return Block count, or zero for NULL.
 */
cds_size_t cds_arena_block_count(const cds_arena_t *arena);

#endif
