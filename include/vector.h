#ifndef CDS_VECTOR_H_
#define CDS_VECTOR_H_

#include "allocator.h"
#include "span.h"

/**
 * @brief Opaque owner of a growable sequence of equal-sized elements.
 *
 * The vector copies bytes. Callers manage resources referenced by those bytes.
 * Growth can invalidate all borrowed pointers and spans. Insertion and removal
 * shift elements at and after the index. Refresh spans after any count change.
 * Destruction invalidates all borrows.
 *
 * Mutations reject NULL vectors with CDS_ERROR_INVALID_ARGUMENT and leave
 * the vector unchanged on failure. Destruction has separate retry rules.
 */
typedef struct cds_vector_t cds_vector_t;

/** @brief Vector creation result. */
typedef struct {
    cds_vector_t* vector; /**< Owned handle on success, NULL on failure. */
    cds_status_t status;  /**< CDS_OK on success or the cause of failure. */
} cds_vector_return_t;

/**
 * @brief Create an empty vector with no reserved storage.
 * @param element_size Nonzero number of bytes per element.
 * @param allocator Borrowed until destruction succeeds, or NULL for the default.
 * @return Owned vector, CDS_ERROR_INVALID_ARGUMENT for zero element size,
 *         or an allocator error.
 */
cds_vector_return_t cds_vector_create(
    cds_size_t element_size,
    const cds_allocator_t* allocator
);

/**
 * @brief Release storage and metadata. NULL succeeds.
 * @return CDS_OK or an allocator error. After failure only retry destruction.
 */
cds_status_t cds_vector_destroy(cds_vector_t* vector);

/** @brief Number of live elements, or zero for NULL. */
cds_size_t cds_vector_count(const cds_vector_t* vector);

/** @brief Number of elements that fit without growth, or zero for NULL. */
cds_size_t cds_vector_capacity(const cds_vector_t* vector);

/** @brief Size of one element in bytes, or zero for NULL. */
cds_size_t cds_vector_element_size(const cds_vector_t* vector);

/** @brief Bytes occupied by live elements, or zero for NULL. */
cds_size_t cds_vector_size_bytes(const cds_vector_t* vector);

/** @brief True for an empty or NULL vector. */
cds_bool_t cds_vector_is_empty(const cds_vector_t* vector);

/** @brief Borrow the live elements for writing. NULL yields an empty span. */
cds_span_t cds_vector_as_span(cds_vector_t* vector);

/** @brief Borrow the live elements for reading. NULL yields an empty span. */
cds_span_const_t cds_vector_as_const_span(const cds_vector_t* vector);

/** @brief Borrow an element, or return NULL for a NULL vector or invalid index. */
void* cds_vector_at(cds_vector_t* vector, cds_size_t index);

/** @brief Borrow a read-only element, or return NULL for invalid input. */
const void* cds_vector_const_at(const cds_vector_t* vector, cds_size_t index);

/**
 * @brief Copy one element from value over an existing element.
 * @return CDS_OK, CDS_ERROR_INVALID_ARGUMENT for NULL input, or
 *         CDS_ERROR_OUT_OF_BOUNDS for index >= count.
 */
cds_status_t cds_vector_set(cds_vector_t* vector, cds_size_t index, const void* value);

/**
 * @brief Ensure capacity for at least capacity elements without changing count.
 * @return CDS_OK, CDS_ERROR_OVERFLOW for an unrepresentable byte count,
 *         CDS_ERROR_INVALID_ARGUMENT for NULL, or an allocator error.
 */
cds_status_t cds_vector_reserve(cds_vector_t* vector, cds_size_t capacity);

/**
 * @brief Set the count, retaining capacity when shrinking. New elements have
 *        all bytes cleared, which may not represent a valid typed value.
 * @return CDS_OK or an error from cds_vector_reserve.
 */
cds_status_t cds_vector_resize(cds_vector_t* vector, cds_size_t count);

/**
 * @brief Insert before index, or append at count. Value must point to one
 *        readable element and may point to an existing element of this vector.
 * @return CDS_OK, CDS_ERROR_INVALID_ARGUMENT for NULL input,
 *         CDS_ERROR_OUT_OF_BOUNDS for index > count, CDS_ERROR_OVERFLOW
 *         if the vector cannot grow, or an allocator error.
 */
cds_status_t cds_vector_insert(cds_vector_t* vector, cds_size_t index, const void* value);

/** @brief Append one element with the same value and error rules as insertion. */
cds_status_t cds_vector_push_back(cds_vector_t* vector, const void* value);

/**
 * @brief Discard one element and shift the remaining suffix left.
 * @return CDS_OK, CDS_ERROR_INVALID_ARGUMENT for NULL, or
 *         CDS_ERROR_OUT_OF_BOUNDS for index >= count.
 */
cds_status_t cds_vector_remove(cds_vector_t* vector, cds_size_t index);

/** @brief Discard the last element. Removal from an empty vector is out of bounds. */
cds_status_t cds_vector_pop_back(cds_vector_t* vector);

/** @brief Discard all elements, retaining capacity. NULL is ignored. */
void cds_vector_clear(cds_vector_t* vector);

#endif
