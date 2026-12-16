#include "storage/buffer.h"
#include "allocator.h"
#include "status.h"
#include <string.h>


cds_buffer_return_t cds_buffer_create(cds_size_t size) {
    cds_buffer_return_t function_response = {
        .buffer = NULL,
        .status = CDS_OK
    };


    const cds_allocator_t* allocator = cds_allocator_default();

    cds_alloc_result_t buffer_alloc = cds_allocator_alloc(allocator, sizeof(cds_buffer_t));

    if (buffer_alloc.status != CDS_OK) {
        function_response.status = buffer_alloc.status;
        return function_response;
    }

    cds_alloc_result_t data_alloc = cds_allocator_alloc(allocator, size);
    if (data_alloc.status != CDS_OK) {
        cds_allocator_free(allocator, buffer_alloc.ptr);
        function_response.status = data_alloc.status;
        return function_response;
    }

    cds_buffer_t* buffer = buffer_alloc.ptr;

    *buffer = (cds_buffer_t) {
        .buffer = data_alloc.ptr,
        .size = size,
        .allocator = allocator
    };

    function_response.buffer = buffer;

    return function_response;
}

cds_buffer_return_t cds_buffer_create_zeroed(cds_size_t size) {
    cds_buffer_return_t response_buffer = cds_buffer_create(size);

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
