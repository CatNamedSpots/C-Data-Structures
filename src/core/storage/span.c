/**
 * @file
 * @brief Non-owning element views over contiguous storage.
 */
#include "span.h"

#include <string.h>

/* Constructors preserve raw fields. Check them before computing byte offsets. */
static cds_status_t validate_span(cds_span_const_t span) {
    if (span.count == 0) {
        return CDS_OK;
    }
    if (span.data == NULL || span.element_size == 0) {
        return CDS_ERROR_INVALID_ARGUMENT;
    }
    if (span.count > SIZE_MAX / span.element_size) {
        return CDS_ERROR_OVERFLOW;
    }
    return CDS_OK;
}

static bool valid_range(cds_span_const_t span, cds_size_t offset, cds_size_t count) {
    /* Checking offset first makes subtraction safe and avoids adding two sizes. */
    return validate_span(span) == CDS_OK && offset <= span.count &&
           count <= span.count - offset;
}

/* Construction */

cds_span_t cds_span_create(void* data, cds_size_t count, cds_size_t element_size) {
    return (cds_span_t) {
        .data = data,
        .count = count,
        .element_size = element_size
    };
}

cds_span_const_t cds_span_const_create( const void* data, cds_size_t count, cds_size_t element_size) {
    return (cds_span_const_t){data, count, element_size};
}

cds_span_const_t cds_span_as_const(cds_span_t span) {
    return cds_span_const_create(span.data, span.count, span.element_size);
}

/* Mutable accessors */

void* cds_span_data(cds_span_t span) {
    return span.data;
}

cds_size_t cds_span_count(cds_span_t span) {
    return span.count;
}

cds_size_t cds_span_element_size(cds_span_t span) {
    return span.element_size;
}

cds_size_t cds_span_size_bytes(cds_span_t span) {
    return cds_span_const_size_bytes(cds_span_as_const(span));
}

cds_bool_t cds_span_is_empty(cds_span_t span) {
    return span.count == 0;
}

/* Const accessors */

const void* cds_span_const_data(cds_span_const_t span) {
    return span.data;
}

cds_size_t cds_span_const_count(cds_span_const_t span) {
    return span.count;
}

cds_size_t cds_span_const_element_size(cds_span_const_t span) {
    return span.element_size;
}

cds_size_t cds_span_const_size_bytes(cds_span_const_t span) {
    if (validate_span(span) != CDS_OK) {
        return 0;
    }
    return span.count * span.element_size;
}

cds_bool_t cds_span_const_is_empty(cds_span_const_t span) {
    return span.count == 0;
}

/* Mutable element access */

void* cds_span_at(cds_span_t span, cds_size_t index) {
    if (!valid_range(cds_span_as_const(span), index, 1)) {
        return NULL;
    }
    return (cds_byte_t *)span.data + index * span.element_size;
}

void* cds_span_front(cds_span_t span) {
    return cds_span_at(span, 0);
}

void* cds_span_back(cds_span_t span) {
    return span.count == 0 ? NULL : cds_span_at(span, span.count - 1);
}

/* Const element access */

const void* cds_span_const_at(
    cds_span_const_t span,
    cds_size_t index
) {
    if (!valid_range(span, index, 1)) {
        return NULL;
    }
    return (const cds_byte_t *)span.data + index * span.element_size;
}

const void* cds_span_const_front(cds_span_const_t span) {
    return cds_span_const_at(span, 0);
}

const void* cds_span_const_back(cds_span_const_t span) {
    return span.count == 0 ? NULL : cds_span_const_at(span, span.count - 1);
}

/* Slicing */

cds_span_t cds_span_subspan(
    cds_span_t span,
    cds_size_t offset,
    cds_size_t count
) {
    if (!valid_range(cds_span_as_const(span), offset, count)) {
        return (cds_span_t){0};
    }
    if (offset != 0) {
        span.data = (cds_byte_t *)span.data + offset * span.element_size;
    }
    span.count = count;
    return span;
}

cds_span_const_t cds_span_const_subspan(
    cds_span_const_t span,
    cds_size_t offset,
    cds_size_t count
) {
    if (!valid_range(span, offset, count)) {
        return (cds_span_const_t){0};
    }
    if (offset != 0) {
        span.data = (const cds_byte_t *)span.data + offset * span.element_size;
    }
    span.count = count;
    return span;
}

/* Memory operations */

cds_status_t cds_span_zero(cds_span_t span) {
    cds_status_t status = validate_span(cds_span_as_const(span));
    if (status != CDS_OK || span.count == 0) {
        return status;
    }
    memset(span.data, 0, span.count * span.element_size);
    return CDS_OK;
}

cds_status_t cds_span_fill(
    cds_span_t span,
    const void* value
) {
    cds_status_t status = validate_span(cds_span_as_const(span));
    if (status != CDS_OK || span.count == 0) {
        return status;
    }
    if (value == NULL) {
        return CDS_ERROR_INVALID_ARGUMENT;
    }

    /* Preserve the value in the first element even when it aliases the span. */
    cds_byte_t *bytes = span.data;
    memmove(bytes, value, span.element_size);
    for (cds_size_t i = 1; i < span.count; i++) {
        memcpy(bytes + i * span.element_size, bytes, span.element_size);
    }
    return CDS_OK;
}

cds_status_t cds_span_copy(
    cds_span_t destination,
    cds_span_const_t source
) {
    cds_status_t status = validate_span(source);
    if (status != CDS_OK) {
        return status;
    }
    status = validate_span(cds_span_as_const(destination));
    if (status != CDS_OK || source.count == 0) {
        return status;
    }
    if (destination.element_size != source.element_size) {
        return CDS_ERROR_INVALID_ARGUMENT;
    }
    if (destination.count < source.count) {
        return CDS_ERROR_OUT_OF_BOUNDS;
    }
    /* Slices of the same storage may overlap in either direction. */
    memmove(destination.data, source.data, source.count * source.element_size);
    return CDS_OK;
}

cds_bool_t cds_span_equals(
    cds_span_const_t lhs,
    cds_span_const_t rhs
) {
    if (lhs.count != rhs.count || lhs.element_size != rhs.element_size ||
        validate_span(lhs) != CDS_OK || validate_span(rhs) != CDS_OK) {
        return false;
    }
    return lhs.count == 0 ||
           memcmp(lhs.data, rhs.data, lhs.count * lhs.element_size) == 0;
}
