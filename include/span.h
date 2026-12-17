#ifndef CDS_SPAN_H_
#define CDS_SPAN_H_

#include "types.h"
#include "status.h"

typedef struct {
    void* data;
    cds_size_t count;
    cds_size_t element_size;
} cds_span_t;

typedef struct {
    const void* data;
    cds_size_t count;
    cds_size_t element_size;
} cds_span_const_t;

/* Construction */
/* Spans borrow storage. Constructors retain the supplied fields. Nonempty
 * spans require non-NULL data, nonzero element size and a byte size that
 * fits in cds_size_t. Invalid spans report zero bytes. */

cds_span_t cds_span_create(
    void* data,
    cds_size_t count,
    cds_size_t element_size
);

cds_span_const_t cds_span_const_create(
    const void* data,
    cds_size_t count,
    cds_size_t element_size
);

cds_span_const_t cds_span_as_const(cds_span_t span);

/* Accessors */

void* cds_span_data(cds_span_t span);
cds_size_t cds_span_count(cds_span_t span);
cds_size_t cds_span_element_size(cds_span_t span);
cds_size_t cds_span_size_bytes(cds_span_t span);
cds_bool_t cds_span_is_empty(cds_span_t span);

const void* cds_span_const_data(cds_span_const_t span);
cds_size_t cds_span_const_count(cds_span_const_t span);
cds_size_t cds_span_const_element_size(cds_span_const_t span);
cds_size_t cds_span_const_size_bytes(cds_span_const_t span);
cds_bool_t cds_span_const_is_empty(cds_span_const_t span);

/* Element access */
/* Invalid or out-of-bounds access returns NULL. */

void* cds_span_at(cds_span_t span, cds_size_t index);
void* cds_span_front(cds_span_t span);
void* cds_span_back(cds_span_t span);

const void* cds_span_const_at(
    cds_span_const_t span,
    cds_size_t index
);

const void* cds_span_const_front(cds_span_const_t span);
const void* cds_span_const_back(cds_span_const_t span);

/* Slicing */
/* Ranges use element units. Empty end slices are valid. Invalid ranges
 * return a zero-initialized span. */

cds_span_t cds_span_subspan(
    cds_span_t span,
    cds_size_t offset,
    cds_size_t count
);

cds_span_const_t cds_span_const_subspan(
    cds_span_const_t span,
    cds_size_t offset,
    cds_size_t count
);

/* Memory operations */
/* Fill repeats one element. Copy permits overlap and writes the source
 * into the destination prefix, requiring matching element sizes for a
 * nonempty source. Empty writes are no-ops. Equality compares count,
 * element size and byte representation. */

cds_status_t cds_span_zero(cds_span_t span);

cds_status_t cds_span_fill(
    cds_span_t span,
    const void* value
);

cds_status_t cds_span_copy(
    cds_span_t destination,
    cds_span_const_t source
);

cds_bool_t cds_span_equals(
    cds_span_const_t lhs,
    cds_span_const_t rhs
);

#endif
