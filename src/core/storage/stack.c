#include "stack.h"
#include "vector.h"

#include <string.h>

/* The opaque stack handle owns one vector. Convert it back to its original
 * type before every access so no separate wrapper allocation is needed. */
cds_stack_return_t cds_stack_create(cds_size_t element_size, const cds_allocator_t* allocator) {
    cds_vector_return_t result = cds_vector_create(element_size, allocator);
    return (cds_stack_return_t){
        .stack = (cds_stack_t*)result.vector,
        .status = result.status
    };
}

cds_status_t cds_stack_destroy(cds_stack_t* stack) {
    return cds_vector_destroy((cds_vector_t*)stack);
}

cds_status_t cds_stack_push(cds_stack_t* stack, const void* value) {
    return cds_vector_push_back((cds_vector_t*)stack, value);
}

cds_status_t cds_stack_peek(const cds_stack_t* stack, void* out) {
    if (!stack || !out) {
        return CDS_ERROR_INVALID_ARGUMENT;
    }
    const cds_vector_t* vector = (const cds_vector_t*)stack;
    cds_size_t count = cds_vector_count(vector);
    if (!count) {
        return CDS_ERROR_OUT_OF_BOUNDS;
    }
    memcpy(out, cds_vector_const_at(vector, count - 1), cds_vector_element_size(vector));
    return CDS_OK;
}

cds_status_t cds_stack_pop(cds_stack_t* stack, void* out) {
    cds_status_t status = cds_stack_peek(stack, out);
    if (status != CDS_OK) {
        return status;
    }
    return cds_vector_pop_back((cds_vector_t*)stack);
}

cds_size_t cds_stack_count(const cds_stack_t* stack) {
    return cds_vector_count((const cds_vector_t*)stack);
}

cds_size_t cds_stack_element_size(const cds_stack_t* stack) {
    return cds_vector_element_size((const cds_vector_t*)stack);
}

cds_bool_t cds_stack_is_empty(const cds_stack_t* stack) {
    return cds_vector_is_empty((const cds_vector_t*)stack);
}

void cds_stack_clear(cds_stack_t* stack) {
    cds_vector_clear((cds_vector_t*)stack);
}
