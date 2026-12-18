#include "array.h"

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    cds_array_return_t scores = cds_array_create_zeroed(3, sizeof(int), NULL);
    if (scores.status != CDS_OK) {
        fprintf(stderr, "%s\n", cds_status_string(scores.status));
        return EXIT_FAILURE;
    }

    /* Save the starting scores before awarding points to the second player. */
    cds_array_return_t snapshot = cds_array_clone(scores.array, NULL);
    if (snapshot.status != CDS_OK) {
        fprintf(stderr, "%s\n", cds_status_string(snapshot.status));
        cds_array_destroy(scores.array);
        return EXIT_FAILURE;
    }

    int points = 15;
    cds_status_t status = cds_array_set(scores.array, 1, &points);
    if (status == CDS_OK) {
        for (size_t i = 0; i < cds_array_count(scores.array); ++i) {
            const int *before = cds_array_const_at(snapshot.array, i);
            const int *after = cds_array_const_at(scores.array, i);
            printf("Player %zu scored %d -> %d\n", i + 1, *before, *after);
        }
    } else {
        fprintf(stderr, "%s\n", cds_status_string(status));
    }

    cds_status_t saved = cds_array_destroy(snapshot.array);
    cds_status_t current = cds_array_destroy(scores.array);
    return status == CDS_OK && saved == CDS_OK && current == CDS_OK
        ? EXIT_SUCCESS : EXIT_FAILURE;
}
