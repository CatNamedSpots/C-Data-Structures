#ifndef CDS_STACK_H_
#define CDS_STACK_H_

#include "allocator.h"

/** Last-in, first-out stack of fixed-size byte copies.
 * Callers own any resources referenced by the copied elements.
 */
typedef struct cds_stack_t cds_stack_t;

typedef struct {
    cds_stack_t* stack; /**< NULL on failure. */
    cds_status_t status;
} cds_stack_return_t;

/** Create an empty stack. Element size must be nonzero.
 * The allocator is borrowed until destruction succeeds. NULL selects the default.
 */
cds_stack_return_t cds_stack_create(cds_size_t element_size, const cds_allocator_t* allocator);

/** NULL succeeds. After a release error, only retry destruction. */
cds_status_t cds_stack_destroy(cds_stack_t* stack);

/** Copy one element onto the top. NULL arguments are invalid.
 * Allocation or overflow errors leave the stack unchanged.
 */
cds_status_t cds_stack_push(cds_stack_t* stack, const void* value);

/** Copy the top element into out without removing it.
 * out must have room for one element. NULL arguments return CDS_ERROR_INVALID_ARGUMENT.
 * An empty stack returns CDS_ERROR_OUT_OF_BOUNDS. Errors leave out unchanged.
 */
cds_status_t cds_stack_peek(const cds_stack_t* stack, void* out);

/** Like peek, then remove the copied element on success. */
cds_status_t cds_stack_pop(cds_stack_t* stack, void* out);

/** Number of elements, or zero for NULL. */
cds_size_t cds_stack_count(const cds_stack_t* stack);

/** Bytes per element, or zero for NULL. */
cds_size_t cds_stack_element_size(const cds_stack_t* stack);

/** True for an empty or NULL stack. */
cds_bool_t cds_stack_is_empty(const cds_stack_t* stack);

/** Discard all elements, retaining capacity. NULL is ignored. */
void cds_stack_clear(cds_stack_t* stack);

#endif
