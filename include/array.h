#ifndef CDS_ARRAY_H_
#define CDS_ARRAY_H_

#include "buffer.h"
#include "span.h"
#include "types.h"

/* Types */

typedef struct cds_array_t cds_array_t;

typedef struct {
    cds_array_t* array;
    cds_status_t status;
} cds_array_return_t;


/* Lifecycle */

/* Creates a fixed array with uninitialised storage. */
/* Both constructors and clone borrow the allocator for the array lifetime.
 * NULL selects the default. Empty arrays are valid. Element size must be nonzero. */
cds_array_return_t cds_array_create(
    cds_size_t count,
    cds_size_t element_size,
    const cds_allocator_t* allocator
);

/* Creates a fixed array with all underlying bytes zeroed. */
cds_array_return_t cds_array_create_zeroed(
    cds_size_t count,
    cds_size_t element_size,
    const cds_allocator_t* allocator
);

/* NULL is a successful no-op. On error, keep the handle and retry destruction.
 * Some storage may already be released, so no other operation is valid. */
cds_status_t cds_array_destroy(cds_array_t* array);


/* Accessors */

/* Returns the number of elements in the array. */
cds_size_t cds_array_count(const cds_array_t* array);

/* Returns the size of an individual element in bytes. */
cds_size_t cds_array_element_size(const cds_array_t* array);

/* Returns the total size of the array in bytes. */
cds_size_t cds_array_size_bytes(const cds_array_t* array);

/* Returns whether the array contains zero elements. */
cds_bool_t cds_array_is_empty(const cds_array_t* array);


/* Element access */

/* Returns a mutable pointer to the element at the given index.
 * Returns NULL if the index is out of bounds.
 */
void* cds_array_at(
    cds_array_t* array,
    cds_size_t index
);

/* Returns a read-only pointer to the element at the given index.
 * Returns NULL if the index is out of bounds.
 */
const void* cds_array_const_at(
    const cds_array_t* array,
    cds_size_t index
);

/* Copies element_size bytes from value into the specified element. */
cds_status_t cds_array_set(
    cds_array_t* array,
    cds_size_t index,
    const void* value
);


/* Span interoperability */

/* Returns a mutable, non-owning span over the array. */
cds_span_t cds_array_as_span(cds_array_t* array);

/* Returns a read-only, non-owning span over the array. */
cds_span_const_t cds_array_as_const_span(
    const cds_array_t* array
);


/* Ownership */

/* Creates an independent copy of the array using the given allocator.
 * Copies element bytes, not resources referenced by those elements.
 */
cds_array_return_t cds_array_clone(
    const cds_array_t* array,
    const cds_allocator_t* allocator
);


/* Memory operations */

/* Sets every byte of the array's storage to zero. */
cds_status_t cds_array_zero(cds_array_t* array);

/* Copies the supplied element value into every array element. */
cds_status_t cds_array_fill(
    cds_array_t* array,
    const void* value
);

/* Copies the source array's contents into the destination.
 * Both arrays must have identical element counts and element sizes.
 */
cds_status_t cds_array_copy(
    cds_array_t* destination,
    const cds_array_t* source
);

/* Compares element counts, element sizes and underlying byte contents. */
cds_bool_t cds_array_equals(
    const cds_array_t* lhs,
    const cds_array_t* rhs
);

#endif
