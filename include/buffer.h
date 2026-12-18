#ifndef CDS_BUFFER_H_
#define CDS_BUFFER_H_

#include "allocator.h"
#include "types.h"
#include "status.h"

/**
 * @brief Owner of a resizable region of contiguous bytes.
 *
 * Callers may modify the bytes. Leave the fields unchanged and pass the
 * original handle to cds_buffer_resize() and cds_buffer_destroy().
 */
typedef struct  {
    void* buffer;                     /**< Start of the owned bytes. */
    cds_size_t size;                  /**< Current length in bytes. */
    const cds_allocator_t* allocator; /**< Borrowed allocator for both allocations. */
} cds_buffer_t;

/** @brief Buffer creation or resize result. */
typedef struct {
    cds_buffer_t* buffer; /**< New or resized handle on success, NULL on failure. */
    cds_status_t status; /**< CDS_OK on success or the cause of failure. */
} cds_buffer_return_t;

/**
 * @brief Allocate a buffer with uninitialised contents.
 * @param size Nonzero storage size in bytes.
 * @param allocator Borrowed allocator, or NULL for the default. Keep its callbacks and
 *        context valid until destruction succeeds.
 * @return Owned buffer on success, or NULL with an allocator error or
 *         CDS_ERROR_INVALID_ARGUMENT for a zero size.
 */
cds_buffer_return_t cds_buffer_create(cds_size_t size, const cds_allocator_t* allocator);

/**
 * @brief Allocate a buffer and clear every byte.
 * @param size Nonzero storage size in bytes.
 * @param allocator Borrowed allocator, or NULL for the default. Keep its callbacks and
 *        context valid until destruction succeeds.
 * @return Owned buffer on success, or NULL with an allocator error or
 *         CDS_ERROR_INVALID_ARGUMENT for a zero size.
 */
cds_buffer_return_t cds_buffer_create_zeroed(cds_size_t size, const cds_allocator_t* allocator);

/**
 * @brief Release the data followed by the buffer metadata.
 * @param buffer Owned buffer, or NULL.
 * @return CDS_OK on success or for NULL. On allocator error, retain the handle only to
 *         retry destruction. Some storage may already have been released.
 */
cds_status_t cds_buffer_destroy(cds_buffer_t* buffer);

/**
 * @brief Resize the data, preserving the common prefix and clearing any new bytes.
 *         Obtain fresh data pointers and spans after a successful size change.
 * @param buffer Live buffer to resize.
 * @param new_size Nonzero target length in bytes.
 * @return Same handle on success, or NULL with CDS_ERROR_INVALID_ARGUMENT for NULL or
 *         zero size, or an allocator error. Failure leaves the original buffer
 *         unchanged.
 */
cds_buffer_return_t cds_buffer_resize(cds_buffer_t* buffer, cds_size_t new_size);

#endif
