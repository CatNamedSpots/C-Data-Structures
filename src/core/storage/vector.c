/**
 * @file
 * @brief Growable contiguous storage with borrowed views of live elements.
 */
#include "vector.h"
#include "buffer.h"

#include <string.h>

struct cds_vector_t {
    cds_buffer_t* buffer;
    cds_size_t element_size;
    cds_size_t count;
    const cds_allocator_t* allocator;
};

cds_vector_return_t cds_vector_create(cds_size_t element_size, const cds_allocator_t* allocator) {
    if (!element_size) {
        return (cds_vector_return_t){
            .vector = NULL,
            .status = CDS_ERROR_INVALID_ARGUMENT
        };
    }
    if (!allocator) {
        allocator = cds_allocator_default();
    }

    cds_alloc_result_t allocation = cds_allocator_alloc(allocator, sizeof(cds_vector_t));
    if (allocation.status != CDS_OK) {
        return (cds_vector_return_t){
            .vector = NULL,
            .status = allocation.status
        };
    }

    cds_vector_t* vector = allocation.ptr;
    *vector = (cds_vector_t){
        .buffer = NULL,
        .element_size = element_size,
        .count = 0,
        .allocator = allocator
    };

    return (cds_vector_return_t){
        .vector = vector,
        .status = CDS_OK
    };
}

cds_status_t cds_vector_destroy(cds_vector_t* vector) {
    if (!vector) {
        return CDS_OK;
    }
    cds_status_t status = cds_buffer_destroy(vector->buffer);
    if (status != CDS_OK) {
        return status;
    }
    /* A retry after this point must release only the vector metadata. */
    vector->buffer = NULL;
    return cds_allocator_free(vector->allocator, vector);
}

cds_size_t cds_vector_count(const cds_vector_t* vector) {
    return vector ? vector->count : 0;
}

cds_size_t cds_vector_capacity(const cds_vector_t* vector) {
    return vector && vector->buffer ? vector->buffer->size / vector->element_size : 0;
}

cds_size_t cds_vector_element_size(const cds_vector_t* vector) {
    return vector ? vector->element_size : 0;
}

cds_size_t cds_vector_size_bytes(const cds_vector_t* vector) {
    return vector ? vector->count * vector->element_size : 0;
}

cds_bool_t cds_vector_is_empty(const cds_vector_t* vector) {
    return cds_vector_count(vector) == 0;
}

cds_span_t cds_vector_as_span(cds_vector_t* vector) {
    return cds_span_create(vector && vector->buffer ? vector->buffer->buffer : NULL,
                           cds_vector_count(vector), cds_vector_element_size(vector));
}

cds_span_const_t cds_vector_as_const_span(const cds_vector_t* vector) {
    return cds_span_const_create(vector && vector->buffer ? vector->buffer->buffer : NULL,
                                 cds_vector_count(vector), cds_vector_element_size(vector));
}

void* cds_vector_at(cds_vector_t* vector, cds_size_t index) {
    return cds_span_at(cds_vector_as_span(vector), index);
}

const void* cds_vector_const_at(const cds_vector_t* vector, cds_size_t index) {
    return cds_span_const_at(cds_vector_as_const_span(vector), index);
}

cds_status_t cds_vector_set(cds_vector_t* vector, cds_size_t index, const void* value) {
    if (!vector || !value) {
        return CDS_ERROR_INVALID_ARGUMENT;
    }
    void* destination = cds_vector_at(vector, index);
    if (!destination) {
        return CDS_ERROR_OUT_OF_BOUNDS;
    }
    memmove(destination, value, vector->element_size);
    return CDS_OK;
}

cds_status_t cds_vector_reserve(cds_vector_t* vector, cds_size_t capacity) {
    if (!vector) {
        return CDS_ERROR_INVALID_ARGUMENT;
    }
    if (capacity <= cds_vector_capacity(vector)) {
        return CDS_OK;
    }
    if (capacity > SIZE_MAX / vector->element_size) {
        return CDS_ERROR_OVERFLOW;
    }

    cds_size_t bytes = capacity * vector->element_size;
    cds_buffer_return_t result = vector->buffer
        ? cds_buffer_resize(vector->buffer, bytes)
        : cds_buffer_create(bytes, vector->allocator);
    if (result.status == CDS_OK) {
        vector->buffer = result.buffer;
    }
    return result.status;
}

cds_status_t cds_vector_resize(cds_vector_t* vector, cds_size_t count) {
    cds_status_t status = cds_vector_reserve(vector, count);
    if (status != CDS_OK) {
        return status;
    }
    if (count > vector->count) {
        cds_byte_t* data = vector->buffer->buffer;
        memset(data + cds_vector_size_bytes(vector), 0,
               (count - vector->count) * vector->element_size);
    }
    vector->count = count;
    return CDS_OK;
}

/* For a full vector with nonzero element size, zero means no room to grow. */
static inline cds_size_t vector_next_capacity(cds_size_t count, cds_size_t element_size)
{
    cds_size_t limit = SIZE_MAX / element_size;
    if (count >= limit) {
        return 0;
    }
    if (count == 0) {
        return 1;
    }
    return count > limit / 2 ? limit : count * 2;
}

cds_status_t cds_vector_insert(cds_vector_t* vector, cds_size_t index, const void* value) {
    if (!vector || !value) {
        return CDS_ERROR_INVALID_ARGUMENT;
    }
    if (index > vector->count) {
        return CDS_ERROR_OUT_OF_BOUNDS;
    }

    cds_size_t count = vector->count;
    cds_size_t width = vector->element_size;

    bool full = count == cds_vector_capacity(vector);
    cds_size_t capacity = full ? vector_next_capacity(count, width) : 0;
    if (full && !capacity) {
        return CDS_ERROR_OVERFLOW;
    }

    /* Track an internal source by index across relocation or a suffix shift.
     * Equality is portable even when value belongs to an unrelated object. */
    cds_size_t source = full ? 0 : index;
    const cds_byte_t* original = cds_vector_as_const_span(vector).data;
    while (source < count && original + source * width != value) {
        ++source;
    }

    if (full) {
        cds_status_t status = cds_vector_reserve(vector, capacity);
        if (status != CDS_OK) {
            return status;
        }
    }

    cds_byte_t* data = vector->buffer->buffer;
    cds_byte_t* slot = data + index * width;
    if (index < count) {
        memmove(slot + width, slot, (count - index) * width);
    }
    if (source < count) {
        if (source >= index) {
            ++source;
        }
        value = data + source * width;
    }
    memcpy(slot, value, width);
    ++vector->count;
    return CDS_OK;
}

cds_status_t cds_vector_push_back(cds_vector_t* vector, const void* value) {
    return cds_vector_insert(vector, cds_vector_count(vector), value);
}

cds_status_t cds_vector_remove(cds_vector_t* vector, cds_size_t index) {
    if (!vector) {
        return CDS_ERROR_INVALID_ARGUMENT;
    }
    if (index >= vector->count) {
        return CDS_ERROR_OUT_OF_BOUNDS;
    }
    cds_size_t remaining = vector->count - index - 1;
    if (remaining) {
        cds_byte_t* slot = cds_vector_at(vector, index);
        memmove(slot, slot + vector->element_size, remaining * vector->element_size);
    }
    --vector->count;
    return CDS_OK;
}

cds_status_t cds_vector_pop_back(cds_vector_t* vector) {
    if (!vector) {
        return CDS_ERROR_INVALID_ARGUMENT;
    }
    if (!vector->count) {
        return CDS_ERROR_OUT_OF_BOUNDS;
    }
    --vector->count;
    return CDS_OK;
}

void cds_vector_clear(cds_vector_t* vector) {
    if (vector) {
        vector->count = 0;
    }
}
