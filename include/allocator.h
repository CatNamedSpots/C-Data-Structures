#ifndef CDS_ALLOCATOR_H_
#define CDS_ALLOCATOR_H_

#include "status.h"
#include "types.h"

/**
 * @brief Result of an allocation or resize request.
 *
 * CDS_OK guarantees a non-NULL pointer to usable storage. Every error
 * guarantees NULL from conforming allocators. Built-in errors are
 * CDS_ERROR_INVALID_ARGUMENT, CDS_ERROR_OVERFLOW and CDS_ERROR_OUT_OF_MEMORY.
 * Custom callback errors are propagated unchanged. Release successful
 * allocations through the allocator that provided them or a valid equivalent.
 */
typedef struct {
    cds_status_t status; /**< Outcome of the request. */
    void *ptr;           /**< Usable storage on success, NULL on failure. */
} cds_alloc_result_t;

/**
 * @brief Allocate uninitialised storage through an allocator implementation.
 * @param context State supplied by the allocator, which may be NULL.
 * @param size Nonzero number of bytes to allocate.
 * @param alignment Nonzero power of two up to _Alignof(max_align_t).
 * @return Aligned storage with CDS_OK, or an error and NULL.
 */
typedef cds_alloc_result_t (*cds_alloc_fn)(
    void *context,
    cds_size_t size,
    cds_size_t alignment
);

/**
 * @brief Resize a live allocation while preserving its alignment and shared prefix.
 * @param context State supplied by the allocator, which may be NULL.
 * @param ptr Live allocation from this allocator or a valid equivalent.
 * @param old_size Original nonzero logical size in bytes.
 * @param new_size Requested nonzero size in bytes, distinct from old_size.
 * @param alignment Original alignment requirement.
 * @return Resized storage with CDS_OK, or an error and NULL with the original
 *         allocation unchanged. On success, use the returned pointer.
 */
typedef cds_alloc_result_t (*cds_realloc_fn)(
    void *context,
    void *ptr,
    cds_size_t old_size,
    cds_size_t new_size,
    cds_size_t alignment
);

/**
 * @brief End the lifetime of a non-NULL allocation.
 * @param context State supplied by the allocator, which may be NULL.
 * @param ptr Live allocation from this allocator or a valid equivalent.
 * @return CDS_OK on success, even for logical frees, or an error that leaves
 *         the allocation valid.
 */
typedef cds_status_t (*cds_free_fn)(
    void *context,
    void *ptr
);

/**
 * @brief Explicitly selected allocation strategy with three mandatory callbacks.
 *
 * Keep the interface unchanged and its context valid while borrowers or
 * allocations depend on it. Use the cds_allocator_* wrappers for validation.
 * Thread safety depends on the implementation and its context.
 */
typedef struct {
    void *context; /**< Optional state forwarded verbatim to each callback. */

    cds_alloc_fn alloc;     /**< Required allocation callback. */
    cds_realloc_fn realloc; /**< Required resize callback. */
    cds_free_fn free;       /**< Required release callback, including for logical frees. */
} cds_allocator_t;

/**
 * @brief Get the shared standard-library heap allocator.
 * @return Borrowed read-only instance valid for the lifetime of the program.
 */
const cds_allocator_t *cds_allocator_default(void);

/**
 * @brief Allocate uninitialised storage aligned to _Alignof(max_align_t).
 * @param allocator Non-NULL allocator with all three callbacks.
 * @param size Nonzero number of bytes to allocate.
 * @return Storage and CDS_OK, or NULL with the error from cds_allocator_alloc_aligned().
 */
cds_alloc_result_t cds_allocator_alloc(
    const cds_allocator_t *allocator, cds_size_t size
);

/**
 * @brief Allocate uninitialised storage with a requested fundamental alignment.
 * @param allocator Non-NULL allocator with all three callbacks.
 * @param size Nonzero number of bytes to allocate.
 * @param alignment Nonzero power of two up to _Alignof(max_align_t).
 * @return Aligned storage and CDS_OK, or NULL with CDS_ERROR_INVALID_ARGUMENT
 *         for invalid input or an error from the allocator.
 */
cds_alloc_result_t cds_allocator_alloc_aligned(
    const cds_allocator_t *allocator, cds_size_t size, cds_size_t alignment
);

/**
 * @brief Allocate zero-filled bytes aligned to _Alignof(max_align_t).
 * @param allocator Non-NULL allocator with all three callbacks.
 * @param count Nonzero number of elements.
 * @param element_size Nonzero size of each element in bytes.
 * @return Storage and CDS_OK, or NULL with the error from cds_allocator_calloc_aligned().
 */
cds_alloc_result_t cds_allocator_calloc(
    const cds_allocator_t *allocator, cds_size_t count, cds_size_t element_size
);

/**
 * @brief Allocate aligned storage and set every requested byte to zero.
 *
 * Zero bytes do not necessarily represent a typed zero value.
 * @param allocator Non-NULL allocator with all three callbacks.
 * @param count Nonzero number of elements.
 * @param element_size Nonzero size of each element in bytes.
 * @param alignment Nonzero power of two up to _Alignof(max_align_t).
 * @return Storage and CDS_OK, or NULL with CDS_ERROR_INVALID_ARGUMENT,
 *         CDS_ERROR_OVERFLOW for the size product, or an allocator error.
 */
cds_alloc_result_t cds_allocator_calloc_aligned(
    const cds_allocator_t *allocator, cds_size_t count,
    cds_size_t element_size, cds_size_t alignment
);

/**
 * @brief Resize an allocation made with the default alignment.
 * @param allocator Non-NULL allocator with all three callbacks.
 * @param ptr Live, non-NULL allocation from this allocator or a valid equivalent.
 * @param old_size Original nonzero logical size in bytes.
 * @param new_size Requested nonzero size in bytes.
 * @return Resized storage and CDS_OK, or NULL with the error from
 *         cds_allocator_realloc_aligned(). Failure leaves ptr valid.
 */
cds_alloc_result_t cds_allocator_realloc(
    const cds_allocator_t *allocator, void *ptr,
    cds_size_t old_size, cds_size_t new_size
);

/**
 * @brief Resize a live allocation while preserving its original alignment.
 *
 * Equal valid sizes return ptr without dispatch. Otherwise use the returned
 * pointer on success. The first min(old_size, new_size) bytes are preserved,
 * and added bytes are uninitialised.
 * @param allocator Non-NULL allocator with all three callbacks.
 * @param ptr Live, non-NULL allocation from this allocator or a valid equivalent.
 * @param old_size Original nonzero logical size in bytes.
 * @param new_size Requested nonzero size in bytes.
 * @param alignment Original alignment, a nonzero power of two up to _Alignof(max_align_t).
 * @return Resized storage and CDS_OK, or NULL with CDS_ERROR_INVALID_ARGUMENT
 *         or an allocator error. Failure leaves the original allocation unchanged.
 */
cds_alloc_result_t cds_allocator_realloc_aligned(
    const cds_allocator_t *allocator, void *ptr,
    cds_size_t old_size, cds_size_t new_size, cds_size_t alignment
);

/**
 * @brief Release an allocation or end its logical lifetime.
 * @param allocator Non-NULL allocator with all three callbacks, even when ptr is NULL.
 * @param ptr NULL or a live allocation from this allocator or a valid equivalent.
 * @return CDS_OK on release or for NULL without dispatch, CDS_ERROR_INVALID_ARGUMENT
 *         for an invalid allocator, or a callback error that leaves ptr valid.
 */
cds_status_t cds_allocator_free(const cds_allocator_t *allocator, void *ptr);

#endif
