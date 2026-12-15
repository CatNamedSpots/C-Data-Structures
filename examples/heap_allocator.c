#include "allocator.h"

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const cds_allocator_t *heap = cds_allocator_default();
    cds_alloc_result_t original = cds_allocator_calloc(heap, 2, sizeof(int));
    if (original.status != CDS_OK) {
        fprintf(stderr, "%s\n", cds_status_string(original.status));
        return EXIT_FAILURE;
    }

    int *values = original.ptr;
    values[0] = 10;
    values[1] = 20;

    cds_alloc_result_t resized = cds_allocator_realloc(
        heap, values, 2 * sizeof(*values), 3 * sizeof(*values)
    );
    if (resized.status != CDS_OK) {
        fprintf(stderr, "%s\n", cds_status_string(resized.status));
        cds_allocator_free(heap, values);
        return EXIT_FAILURE;
    }

    values = resized.ptr;
    values[2] = 30;
    printf("%d %d %d\n", values[0], values[1], values[2]);

    return cds_allocator_free(heap, values) == CDS_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
