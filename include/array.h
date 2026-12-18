#ifndef CDS_ARRAY_H_
#define CDS_ARRAY_H_

#include "buffer.h"
#include "span.h"
#include "types.h"

/**
 * @brief Opaque owner of a fixed number of contiguous, equal-sized elements.
 *
 * Element pointers and spans borrow the storage. Finish using them before
 * destruction. The array manages only the element bytes. Callers manage any
 * resources referenced by those bytes.
 */
typedef struct cds_array_t cds_array_t;

/** @brief Array creation or cloning result. */
typedef struct {
    cds_array_t* array;   /**< Owned handle on success, NULL on failure. */
    cds_status_t status; /**< CDS_OK on success or the cause of failure. */
} cds_array_return_t;

/**
 * @brief Create a fixed array with uninitialised element storage.
 * @param count Number of elements. Zero creates an empty array.
 * @param element_size Nonzero size of one element in bytes.
 * @param allocator Borrowed allocator, or NULL for the default. Keep its callbacks and
 *        context valid until destruction succeeds.
 * @return Owned array on success, or NULL with CDS_ERROR_INVALID_ARGUMENT for zero
 *         element size, CDS_ERROR_OVERFLOW for an unrepresentable byte count, or an
 *         allocator error.
 */
cds_array_return_t cds_array_create(
    cds_size_t count,
    cds_size_t element_size,
    const cds_allocator_t* allocator
);

/**
 * @brief Create a fixed array with every byte cleared. All-zero bytes need not represent
 *         a valid value of the element type.
 * @param count Number of elements. Zero creates an empty array.
 * @param element_size Nonzero size of one element in bytes.
 * @param allocator Borrowed allocator, or NULL for the default. Keep its callbacks and
 *        context valid until destruction succeeds.
 * @return Owned array on success, or NULL with CDS_ERROR_INVALID_ARGUMENT for zero
 *         element size, CDS_ERROR_OVERFLOW for an unrepresentable byte count, or an
 *         allocator error.
 */
cds_array_return_t cds_array_create_zeroed(
    cds_size_t count,
    cds_size_t element_size,
    const cds_allocator_t* allocator
);

/**
 * @brief Release the element storage and array metadata.
 * @param array Owned array, or NULL.
 * @return CDS_OK on success or for NULL. On allocator error, retain the handle only to
 *         retry destruction. Some storage may already have been released.
 */
cds_status_t cds_array_destroy(cds_array_t* array);

/**
 * @brief Query the number of elements.
 * @param array Live array, or NULL.
 * @return Element count, or zero for NULL.
 */
cds_size_t cds_array_count(const cds_array_t* array);

/**
 * @brief Query the element width.
 * @param array Live array, or NULL.
 * @return Bytes per element, including for an empty array, or zero for NULL.
 */
cds_size_t cds_array_element_size(const cds_array_t* array);

/**
 * @brief Query the size of the element storage.
 * @param array Live array, or NULL.
 * @return Element count multiplied by element size, or zero for NULL.
 */
cds_size_t cds_array_size_bytes(const cds_array_t* array);

/**
 * @brief Check whether the array has any elements.
 * @param array Live array, or NULL.
 * @return True for an empty array or NULL.
 */
cds_bool_t cds_array_is_empty(const cds_array_t* array);

/**
 * @brief Borrow a mutable element pointer.
 * @param array Live array, or NULL.
 * @param index Zero-based element index.
 * @return Element address, or NULL for a missing array or invalid index.
 */
void* cds_array_at(
    cds_array_t* array,
    cds_size_t index
);

/**
 * @brief Borrow a read-only element pointer.
 * @param array Live array, or NULL.
 * @param index Zero-based element index.
 * @return Element address, or NULL for a missing array or invalid index.
 */
const void* cds_array_const_at(
    const cds_array_t* array,
    cds_size_t index
);

/**
 * @brief Copy one element into the array. Overlap is permitted.
 * @param array Live array.
 * @param index Zero-based element index.
 * @param value Readable address of one complete element.
 * @return CDS_OK on success, CDS_ERROR_INVALID_ARGUMENT for a NULL argument or
 *         CDS_ERROR_OUT_OF_BOUNDS for an invalid index.
 */
cds_status_t cds_array_set(
    cds_array_t* array,
    cds_size_t index,
    const void* value
);

/**
 * @brief Borrow a mutable view of all elements.
 * @param array Live array, or NULL.
 * @return View sharing the array storage, or a zero-initialised span for NULL.
 */
cds_span_t cds_array_as_span(cds_array_t* array);

/**
 * @brief Borrow a read-only view of all elements.
 * @param array Live array, or NULL.
 * @return View sharing the array storage, or a zero-initialised span for NULL.
 */
cds_span_const_t cds_array_as_const_span(
    const cds_array_t* array
);

/**
 * @brief Copy the element bytes into independent storage. Pointer values still refer to
 *         the same objects.
 * @param array Live array.
 * @param allocator Borrowed allocator, or NULL for the default. Keep its callbacks and
 *        context valid until destruction succeeds.
 * @return Owned copy on success, or NULL with CDS_ERROR_INVALID_ARGUMENT for a NULL
 *         source or an allocation error.
 */
cds_array_return_t cds_array_clone(
    const cds_array_t* array,
    const cds_allocator_t* allocator
);

/**
 * @brief Clear every byte of element storage.
 * @param array Live array.
 * @return CDS_OK even for an empty array, or CDS_ERROR_INVALID_ARGUMENT for NULL.
 */
cds_status_t cds_array_zero(cds_array_t* array);

/**
 * @brief Repeat one element across the array.
 * @param array Live array.
 * @param value Readable element, possibly within the array. Ignored for an empty array.
 * @return CDS_OK on success or CDS_ERROR_INVALID_ARGUMENT for a NULL array or missing
 *         value in a nonempty array.
 */
cds_status_t cds_array_fill(
    cds_array_t* array,
    const void* value
);

/**
 * @brief Copy all element bytes between arrays of identical shape.
 * @param destination Live destination array. Self-copy is valid.
 * @param source Live source array.
 * @return CDS_OK on success or CDS_ERROR_INVALID_ARGUMENT for NULL, different element
 *         counts or different element sizes.
 */
cds_status_t cds_array_copy(
    cds_array_t* destination,
    const cds_array_t* source
);

/**
 * @brief Compare element counts, element sizes and bytes, including padding.
 * @param lhs Live array, or NULL.
 * @param rhs Live array, or NULL.
 * @return True if both arrays exist and match, false otherwise.
 */
cds_bool_t cds_array_equals(
    const cds_array_t* lhs,
    const cds_array_t* rhs
);

#endif
