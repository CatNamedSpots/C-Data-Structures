#include "span.h"

#include <stdio.h>
#include <stdlib.h>

static void print_samples(cds_span_const_t samples)
{
    for (size_t i = 0; i < cds_span_const_count(samples); ++i) {
        const int *sample = cds_span_const_at(samples, i);
        printf("%s%d", i == 0 ? "" : " ", *sample);
    }
    putchar('\n');
}

int main(void)
{
    int samples[] = {10, 20, 99, 99, 50};
    size_t count = sizeof(samples) / sizeof(samples[0]);
    cds_span_t all = cds_span_create(samples, count, sizeof(samples[0]));
    print_samples(cds_span_as_const(all));

    /* Replace two bad readings with the last good sample. Offsets count elements. */
    cds_span_t missing = cds_span_subspan(all, 2, 2);
    cds_status_t status = cds_span_fill(missing, cds_span_at(all, 1));
    if (status != CDS_OK) {
        fprintf(stderr, "%s\n", cds_status_string(status));
        return EXIT_FAILURE;
    }

    /* Both views borrow the local array, so neither needs to be freed. */
    print_samples(cds_span_as_const(all));
    return EXIT_SUCCESS;
}
