#include "array.h"
#include "buffer.h"
#include "status.h"

/* Private structure */

struct cds_array_t {
    cds_buffer_t* buffer;
    cds_size_t element_size;
};


cds_array_return_t create_array_function_response(cds_buffer_t* buffer, cds_status_t status) {
    cds_array_return_t response = {
        .array = buffer,
        .status = status
    };

    return response;
}


/* Lifecycle */

cds_array_return_t cds_array_create( cds_size_t count, cds_size_t element_size, const cds_allocator_t* allocator) {
    cds_size_t buffer_size = count * element_size;
    cds_buffer_return_t buffer_return_data = cds_buffer_create(buffer_size);

    return create_array_function_response(buffer_return_data.buffer, buffer_return_data.status);
}

cds_array_return_t cds_array_create_zeroed( cds_size_t count, cds_size_t element_size, const cds_allocator_t* allocator) {
}

void cds_array_destroy(cds_array_t* array) {
}


/* Accessors */

cds_size_t cds_array_count(const cds_array_t* array) {
}

cds_size_t cds_array_element_size(const cds_array_t* array) {
}

cds_size_t cds_array_size_bytes(const cds_array_t* array) {
}

cds_bool_t cds_array_is_empty(const cds_array_t* array) {
}


/* Element access */

void* cds_array_at(
    cds_array_t* array,
    cds_size_t index
) {
}

const void* cds_array_const_at(
    const cds_array_t* array,
    cds_size_t index
) {
}

cds_status_t cds_array_set(
    cds_array_t* array,
    cds_size_t index,
    const void* value
) {
}


/* Span interoperability */

cds_span_t cds_array_as_span(cds_array_t* array) {
}

cds_span_const_t cds_array_as_const_span(
    const cds_array_t* array
) {
}


/* Ownership */

cds_array_return_t cds_array_clone(
    const cds_array_t* array,
    const cds_allocator_t* allocator
) {
}


/* Memory operations */

cds_status_t cds_array_zero(cds_array_t* array) {
}

cds_status_t cds_array_fill(
    cds_array_t* array,
    const void* value
) {
}

cds_status_t cds_array_copy(
    cds_array_t* destination,
    const cds_array_t* source
) {
}

cds_bool_t cds_array_equals(
    const cds_array_t* lhs,
    const cds_array_t* rhs
) {
}
