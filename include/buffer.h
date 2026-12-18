#ifndef CDS_BUFFER_H_
#define CDS_BUFFER_H_

#include "allocator.h"
#include "types.h"
#include "status.h"

typedef struct  {
    void* buffer;
    cds_size_t size;
    const cds_allocator_t* allocator;
} cds_buffer_t;

typedef struct {
    cds_buffer_t* buffer;
    cds_status_t status;
} cds_buffer_return_t;


/* NULL selects the default allocator. A custom allocator must outlive the buffer. */
cds_buffer_return_t cds_buffer_create(cds_size_t size, const cds_allocator_t* allocator);
cds_buffer_return_t cds_buffer_create_zeroed(cds_size_t size, const cds_allocator_t* allocator);
/* NULL is a successful no-op. On error, keep the handle only to retry
 * destruction. The data may already have been released. */
cds_status_t cds_buffer_destroy(cds_buffer_t* buffer);
/* Success preserves the handle and zeroes any newly added bytes. Data
 * pointers may change. Failure returns NULL and leaves the buffer unchanged. */
cds_buffer_return_t cds_buffer_resize(cds_buffer_t* buffer, cds_size_t new_size);

#endif
