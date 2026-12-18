#include "buffer.h"
#include "allocator.h"
#include "status.h"
#include <string.h>


cds_buffer_return_t create_buffer_function_response(cds_buffer_t* buffer, cds_status_t status) {
    cds_buffer_return_t response = {
        .buffer = buffer,
        .status = status
    };

    return response;
}


cds_buffer_return_t cds_buffer_create(cds_size_t size, const cds_allocator_t* allocator) {
    if (!allocator) allocator = cds_allocator_default();

    cds_alloc_result_t buffer_alloc = cds_allocator_alloc(allocator, sizeof(cds_buffer_t));

    if (buffer_alloc.status != CDS_OK) {
        return create_buffer_function_response(NULL, buffer_alloc.status);
    }

    cds_alloc_result_t data_alloc = cds_allocator_alloc(allocator, size);
    if (data_alloc.status != CDS_OK) {
        cds_allocator_free(allocator, buffer_alloc.ptr);
        return create_buffer_function_response(NULL, data_alloc.status);
    }

    cds_buffer_t* buffer = buffer_alloc.ptr;

    *buffer = (cds_buffer_t) {
        .buffer = data_alloc.ptr,
        .size = size,
        .allocator = allocator
    };

    return create_buffer_function_response(buffer, CDS_OK);
}

cds_buffer_return_t cds_buffer_create_zeroed(cds_size_t size, const cds_allocator_t* allocator) {
    cds_buffer_return_t response_buffer = cds_buffer_create(size, allocator);

    if (response_buffer.status != CDS_OK) {
        return response_buffer;
    }

    memset(response_buffer.buffer->buffer, 0, response_buffer.buffer->size);
    return response_buffer;
}

cds_status_t cds_buffer_destroy(cds_buffer_t* buffer) {
    if (buffer == NULL) {
        return CDS_OK;
    }

    const cds_allocator_t* allocator = buffer->allocator;
    cds_status_t status = cds_allocator_free(allocator, buffer->buffer);
    if (status != CDS_OK) {
        return status;
    }

    return cds_allocator_free(allocator, buffer);
}

cds_buffer_return_t cds_buffer_resize(cds_buffer_t* buffer, cds_size_t new_size) {
    if (buffer == NULL || new_size == 0) {
        return create_buffer_function_response(NULL, CDS_ERROR_INVALID_ARGUMENT);

    }

    cds_size_t copy_size = buffer->size < new_size ? buffer->size : new_size;

    cds_buffer_return_t new_buffer = cds_buffer_create_zeroed(new_size, buffer->allocator);
    if (new_buffer.status != CDS_OK) {
        return create_buffer_function_response(NULL, new_buffer.status);
    }

    memcpy(new_buffer.buffer->buffer, buffer->buffer, copy_size);

    cds_buffer_destroy(buffer);

    return create_buffer_function_response(new_buffer.buffer, CDS_OK);
}
