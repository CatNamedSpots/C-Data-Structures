/**
 * @file
 * @brief Fixed arrays with owned storage and borrowed span views.
 */
#include "array.h"
#include "buffer.h"

#include <string.h>

/* Empty arrays and partially destroyed arrays need the allocator even when
 * there is no live buffer from which to retrieve it. */
struct cds_array_t {
    cds_buffer_t* buffer;
    cds_size_t element_size;
    const cds_allocator_t* allocator;
};

static cds_array_return_t create_array(cds_size_t count, cds_size_t element_size,
                                       const cds_allocator_t* allocator, bool zeroed) {
    if (!element_size) {
        return (cds_array_return_t){NULL, CDS_ERROR_INVALID_ARGUMENT};
    }
    if (count > SIZE_MAX / element_size) {
        return (cds_array_return_t){NULL, CDS_ERROR_OVERFLOW};
    }
    if (!allocator) allocator = cds_allocator_default();

    cds_alloc_result_t allocation = cds_allocator_alloc(allocator, sizeof(cds_array_t));
    if (allocation.status != CDS_OK) {
        return (cds_array_return_t){NULL, allocation.status};
    }
    cds_array_t* array = allocation.ptr;
    *array = (cds_array_t){NULL, element_size, allocator};

    /* Empty arrays own only their metadata. Allocators require nonzero sizes. */
    if (count) {
        cds_size_t size = count * element_size;
        cds_buffer_return_t result = zeroed ? cds_buffer_create_zeroed(size, allocator)
                                            : cds_buffer_create(size, allocator);
        if (result.status != CDS_OK) {
            cds_allocator_free(allocator, array);
            return (cds_array_return_t){NULL, result.status};
        }
        array->buffer = result.buffer;
    }
    return (cds_array_return_t){array, CDS_OK};
}

cds_array_return_t cds_array_create(cds_size_t count, cds_size_t element_size,
                                    const cds_allocator_t* allocator) {
    return create_array(count, element_size, allocator, false);
}

cds_array_return_t cds_array_create_zeroed(cds_size_t count, cds_size_t element_size,
                                           const cds_allocator_t* allocator) {
    return create_array(count, element_size, allocator, true);
}

cds_status_t cds_array_destroy(cds_array_t* array) {
    if (!array) return CDS_OK;

    cds_status_t status = cds_buffer_destroy(array->buffer);
    if (status != CDS_OK) {
        return status;
    }
    /* A retry after this point must release only the array itself. */
    array->buffer = NULL;
    return cds_allocator_free(array->allocator, array);
}

cds_size_t cds_array_size_bytes(const cds_array_t* array) {
    return array && array->buffer ? array->buffer->size : 0;
}

cds_size_t cds_array_count(const cds_array_t* array) {
    return array ? cds_array_size_bytes(array) / array->element_size : 0;
}

cds_size_t cds_array_element_size(const cds_array_t* array) {
    return array ? array->element_size : 0;
}

cds_bool_t cds_array_is_empty(const cds_array_t* array) {
    return cds_array_count(array) == 0;
}

cds_span_t cds_array_as_span(cds_array_t* array) {
    return cds_span_create(array && array->buffer ? array->buffer->buffer : NULL,
                           cds_array_count(array), cds_array_element_size(array));
}

cds_span_const_t cds_array_as_const_span(const cds_array_t* array) {
    return cds_span_const_create(array && array->buffer ? array->buffer->buffer : NULL,
                                 cds_array_count(array), cds_array_element_size(array));
}

void* cds_array_at(cds_array_t* array, cds_size_t index) {
    return cds_span_at(cds_array_as_span(array), index);
}

const void* cds_array_const_at(const cds_array_t* array, cds_size_t index) {
    return cds_span_const_at(cds_array_as_const_span(array), index);
}

cds_status_t cds_array_set(cds_array_t* array, cds_size_t index, const void* value) {
    if (!array || !value) return CDS_ERROR_INVALID_ARGUMENT;
    void* dst = cds_array_at(array, index);
    if (!dst) return CDS_ERROR_OUT_OF_BOUNDS;
    memmove(dst, value, array->element_size);
    return CDS_OK;
}

cds_array_return_t cds_array_clone(const cds_array_t* array, const cds_allocator_t* allocator) {
    if (!array) return (cds_array_return_t){NULL, CDS_ERROR_INVALID_ARGUMENT};
    cds_array_return_t result = cds_array_create(cds_array_count(array), array->element_size, allocator);
    if (result.status == CDS_OK && array->buffer) {
        memcpy(result.array->buffer->buffer, array->buffer->buffer, array->buffer->size);
    }
    return result;
}

cds_status_t cds_array_zero(cds_array_t* array) {
    return array ? cds_span_zero(cds_array_as_span(array)) : CDS_ERROR_INVALID_ARGUMENT;
}

cds_status_t cds_array_fill(cds_array_t* array, const void* value) {
    return array ? cds_span_fill(cds_array_as_span(array), value) : CDS_ERROR_INVALID_ARGUMENT;
}

cds_status_t cds_array_copy(cds_array_t* destination, const cds_array_t* source) {
    if (!destination || !source) return CDS_ERROR_INVALID_ARGUMENT;
    /* Span copies permit a larger destination. Arrays require an exact fit. */
    if (destination->element_size != source->element_size ||
        cds_array_count(destination) != cds_array_count(source)) {
        return CDS_ERROR_INVALID_ARGUMENT;
    }
    return cds_span_copy(cds_array_as_span(destination), cds_array_as_const_span(source));
}

cds_bool_t cds_array_equals(const cds_array_t* lhs, const cds_array_t* rhs) {
    return lhs && rhs && lhs->element_size == rhs->element_size &&
           cds_span_equals(cds_array_as_const_span(lhs), cds_array_as_const_span(rhs));
}
