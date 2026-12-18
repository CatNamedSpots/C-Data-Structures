/* Standalone diagnostic for allocators that reject a release. Run from the repo root:
 * cc -Iinclude tests/storage/check_release_failures.c src/core/allocator.c \
 *    src/core/storage/{array,buffer,span}.c -o /tmp/check-release && /tmp/check-release
 */
#include "array.h"
#include <stdio.h>

typedef struct {
    void *live[8];
    size_t count;
    bool reject_next;
} tracker_t;

static cds_alloc_result_t allocate(void *context, size_t size, size_t alignment)
{
    tracker_t *tracker = context;
    if (tracker->count == 8) return (cds_alloc_result_t){CDS_ERROR_OUT_OF_MEMORY, NULL};
    cds_alloc_result_t r = cds_allocator_alloc_aligned(cds_allocator_default(), size, alignment);
    if (r.status == CDS_OK) tracker->live[tracker->count++] = r.ptr;
    return r;
}

static cds_status_t release(void *context, void *ptr)
{
    tracker_t *tracker = context;
    if (tracker->reject_next) {
        tracker->reject_next = false;
        return CDS_ERROR_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < tracker->count; ++i) {
        if (tracker->live[i] == ptr) {
            tracker->live[i] = tracker->live[--tracker->count];
            return cds_allocator_free(cds_allocator_default(), ptr);
        }
    }
    return CDS_ERROR_INVALID_ARGUMENT;
}

static int report(tracker_t *tracker, const char *operation)
{
    int failed = tracker->count != 0;
    printf("%s left %zu allocations live\n", operation, tracker->count);
    while (tracker->count) {
        cds_allocator_free(cds_allocator_default(), tracker->live[--tracker->count]);
    }
    return failed;
}

int main(void)
{
    tracker_t tracker = {0};
    cds_allocator_t allocator = *cds_allocator_default();
    allocator.context = &tracker;
    allocator.alloc = allocate;
    allocator.free = release;

    cds_buffer_return_t original = cds_buffer_create(4, &allocator);
    if (original.status != CDS_OK) return 2;
    tracker.reject_next = true;
    cds_buffer_return_t resized = cds_buffer_resize(original.buffer, 8);
    printf("resize returned %s\n", resized.status == CDS_OK ? "success" : "failure");
    cds_buffer_destroy(resized.status == CDS_OK ? resized.buffer : original.buffer);
    int failed = report(&tracker, "resize and destroy");

    cds_array_return_t array = cds_array_create(1, 4, &allocator);
    if (array.status != CDS_OK) return 2;
    tracker.reject_next = true;
    cds_array_destroy(array.array);
    failed |= report(&tracker, "array destroy");
    return failed;
}
