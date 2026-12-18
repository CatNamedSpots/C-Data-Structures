#ifndef CDS_SPAN_H_
#define CDS_SPAN_H_

#include "types.h"
#include "status.h"

/**
 * @brief Mutable view of contiguous elements in borrowed storage.
 *
 * Keep the backing storage alive and at the same address while using the
 * view or its slices. A nonempty span requires non-NULL data, nonzero width
 * and a byte count representable in cds_size_t. The caller must ensure the
 * region actually contains that many bytes. Empty spans may have NULL data.
 */
typedef struct {
    void* data;              /**< Borrowed writable storage. */
    cds_size_t count;        /**< Number of elements. */
    cds_size_t element_size; /**< Size of each element in bytes. */
} cds_span_t;

/** @brief Read-only view with the same lifetime and validity rules as cds_span_t. */
typedef struct {
    const void* data;        /**< Borrowed readable storage. */
    cds_size_t count;        /**< Number of elements. */
    cds_size_t element_size; /**< Size of each element in bytes. */
} cds_span_const_t;

/**
 * @brief Construct a mutable view without checking or copying storage.
 * @param data Borrowed storage, possibly NULL for zero elements.
 * @param count Number of elements.
 * @param element_size Bytes per element. Must be positive for a nonempty span.
 * @return Span retaining the supplied fields.
 */
cds_span_t cds_span_create(
    void* data,
    cds_size_t count,
    cds_size_t element_size
);

/**
 * @brief Construct a read-only view without checking or copying storage.
 * @param data Borrowed storage, possibly NULL for zero elements.
 * @param count Number of elements.
 * @param element_size Bytes per element. Must be positive for a nonempty span.
 * @return Span retaining the supplied fields.
 */
cds_span_const_t cds_span_const_create(
    const void* data,
    cds_size_t count,
    cds_size_t element_size
);

/**
 * @brief Borrow a read-only view of the same bytes.
 * @param span Span to inspect.
 * @return Read-only span with the same data, count and element size.
 */
cds_span_const_t cds_span_as_const(cds_span_t span);

/**
 * @brief Query the stored address.
 * @param span Span to inspect.
 * @return Borrowed data pointer as supplied.
 */
void* cds_span_data(cds_span_t span);

/**
 * @brief Query the stored length.
 * @param span Span to inspect.
 * @return Number of elements as supplied.
 */
cds_size_t cds_span_count(cds_span_t span);

/**
 * @brief Query the stored element width.
 * @param span Span to inspect.
 * @return Bytes per element as supplied.
 */
cds_size_t cds_span_element_size(cds_span_t span);

/**
 * @brief Compute the byte length with overflow checking.
 * @param span Span to inspect.
 * @return Total bytes, or zero for an empty or invalid span.
 */
cds_size_t cds_span_size_bytes(cds_span_t span);

/**
 * @brief Check the element count.
 * @param span Span to inspect.
 * @return True exactly when the count is zero.
 */
cds_bool_t cds_span_is_empty(cds_span_t span);

/**
 * @brief Query the stored address.
 * @param span Span to inspect.
 * @return Borrowed data pointer as supplied.
 */
const void* cds_span_const_data(cds_span_const_t span);

/**
 * @brief Query the stored length.
 * @param span Span to inspect.
 * @return Number of elements as supplied.
 */
cds_size_t cds_span_const_count(cds_span_const_t span);

/**
 * @brief Query the stored element width.
 * @param span Span to inspect.
 * @return Bytes per element as supplied.
 */
cds_size_t cds_span_const_element_size(cds_span_const_t span);

/**
 * @brief Compute the byte length with overflow checking.
 * @param span Span to inspect.
 * @return Total bytes, or zero for an empty or invalid span.
 */
cds_size_t cds_span_const_size_bytes(cds_span_const_t span);

/**
 * @brief Check the element count.
 * @param span Span to inspect.
 * @return True exactly when the count is zero.
 */
cds_bool_t cds_span_const_is_empty(cds_span_const_t span);

/**
 * @brief Borrow a mutable pointer to an element.
 * @param span Span to inspect.
 * @param index Zero-based element index.
 * @return Element address, or NULL for an invalid span or index.
 */
void* cds_span_at(cds_span_t span, cds_size_t index);

/**
 * @brief Borrow a mutable pointer to the first element.
 * @param span Span to inspect.
 * @return First element address, or NULL for an empty or invalid span.
 */
void* cds_span_front(cds_span_t span);

/**
 * @brief Borrow a mutable pointer to the last element.
 * @param span Span to inspect.
 * @return Last element address, or NULL for an empty or invalid span.
 */
void* cds_span_back(cds_span_t span);

/**
 * @brief Borrow a read-only pointer to an element.
 * @param span Span to inspect.
 * @param index Zero-based element index.
 * @return Element address, or NULL for an invalid span or index.
 */
const void* cds_span_const_at(
    cds_span_const_t span,
    cds_size_t index
);

/**
 * @brief Borrow a read-only pointer to the first element.
 * @param span Span to inspect.
 * @return First element address, or NULL for an empty or invalid span.
 */
const void* cds_span_const_front(cds_span_const_t span);

/**
 * @brief Borrow a read-only pointer to the last element.
 * @param span Span to inspect.
 * @return Last element address, or NULL for an empty or invalid span.
 */
const void* cds_span_const_back(cds_span_const_t span);

/**
 * @brief Borrow a mutable slice measured in elements.
 * @param span Parent view.
 * @param offset Starting index. The end position permits an empty slice.
 * @param count Number of elements to include.
 * @return View retaining the element size, or a zero-initialised span for an invalid
 *         input or range.
 */
cds_span_t cds_span_subspan(
    cds_span_t span,
    cds_size_t offset,
    cds_size_t count
);

/**
 * @brief Borrow a read-only slice measured in elements.
 * @param span Parent view.
 * @param offset Starting index. The end position permits an empty slice.
 * @param count Number of elements to include.
 * @return View retaining the element size, or a zero-initialised span for an invalid
 *         input or range.
 */
cds_span_const_t cds_span_const_subspan(
    cds_span_const_t span,
    cds_size_t offset,
    cds_size_t count
);

/**
 * @brief Clear every byte of a valid span.
 * @param span Writable destination.
 * @return CDS_OK for success or an empty span, CDS_ERROR_INVALID_ARGUMENT for missing
 *         data or zero width in a nonempty span, or CDS_ERROR_OVERFLOW for an
 *         unrepresentable size.
 */
cds_status_t cds_span_zero(cds_span_t span);

/**
 * @brief Repeat one element across a span. The value may overlap the destination.
 * @param span Writable destination.
 * @param value Readable address of one element. Ignored for an empty span.
 * @return CDS_OK for success or an empty span, CDS_ERROR_INVALID_ARGUMENT for missing
 *         data, zero width or NULL value on a nonempty span, or CDS_ERROR_OVERFLOW for
 *         an unrepresentable size.
 */
cds_status_t cds_span_fill(
    cds_span_t span,
    const void* value
);

/**
 * @brief Copy into the destination prefix, preserving any remaining elements. Overlap is
 *         permitted.
 * @param destination Writable span with room for the source.
 * @param source Readable span. A nonempty source requires matching element sizes. Both
 *        spans are validated even for an empty source.
 * @return CDS_OK on success, CDS_ERROR_INVALID_ARGUMENT for invalid fields or
 *         incompatible widths, CDS_ERROR_OVERFLOW for an unrepresentable size or
 *         CDS_ERROR_OUT_OF_BOUNDS for insufficient space.
 */
cds_status_t cds_span_copy(
    cds_span_t destination,
    cds_span_const_t source
);

/**
 * @brief Compare counts, element sizes and bytes, including padding.
 * @param lhs First readable span.
 * @param rhs Second readable span.
 * @return True for valid spans with identical fields for count and width and equal
 *         contents. Invalid spans compare unequal.
 */
cds_bool_t cds_span_equals(
    cds_span_const_t lhs,
    cds_span_const_t rhs
);

#endif
