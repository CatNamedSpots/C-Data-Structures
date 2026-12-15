#include "allocator.h"
#include "unity.h"

#include <string.h>

static bool fail_malloc;
static bool fail_realloc;
static unsigned malloc_failures;
static unsigned realloc_failures;

void *__real_malloc(size_t size);
void *__real_realloc(void *ptr, size_t size);

void *__wrap_malloc(size_t size)
{
    if (fail_malloc) {
        malloc_failures++;
        return NULL;
    }
    return __real_malloc(size);
}

void *__wrap_realloc(void *ptr, size_t size)
{
    if (fail_realloc) {
        realloc_failures++;
        return NULL;
    }
    return __real_realloc(ptr, size);
}

void setUp(void)
{
    fail_malloc = false;
    fail_realloc = false;
    malloc_failures = 0;
    realloc_failures = 0;
}

void tearDown(void) {}

static void test_heap_allocation_failure_and_recovery(void)
{
    const cds_allocator_t *heap = cds_allocator_default();

    fail_malloc = true;
    cds_alloc_result_t allocation = cds_allocator_alloc(heap, 16);
    cds_alloc_result_t zeroed = cds_allocator_calloc(heap, 4, 4);
    fail_malloc = false;

    TEST_ASSERT_EQUAL_UINT(2, malloc_failures);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, allocation.status);
    TEST_ASSERT_NULL(allocation.ptr);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, zeroed.status);
    TEST_ASSERT_NULL(zeroed.ptr);

    allocation = cds_allocator_alloc(heap, 16);
    TEST_ASSERT_EQUAL_INT(CDS_OK, allocation.status);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_allocator_free(heap, allocation.ptr));
}

static void test_heap_resize_failure_preserves_live_allocation(void)
{
    const cds_allocator_t *heap = cds_allocator_default();
    cds_alloc_result_t original = cds_allocator_alloc(heap, 16);
    TEST_ASSERT_EQUAL_INT(CDS_OK, original.status);
    memset(original.ptr, 0xa5, 16);

    fail_realloc = true;
    cds_alloc_result_t grow = cds_allocator_realloc(heap, original.ptr, 16, 32);
    cds_alloc_result_t shrink = cds_allocator_realloc(heap, original.ptr, 16, 8);
    fail_realloc = false;

    TEST_ASSERT_EQUAL_UINT(2, realloc_failures);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, grow.status);
    TEST_ASSERT_NULL(grow.ptr);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, shrink.status);
    TEST_ASSERT_NULL(shrink.ptr);
    TEST_ASSERT_EACH_EQUAL_UINT8(0xa5, original.ptr, 16);

    grow = cds_allocator_realloc(heap, original.ptr, 16, 32);
    TEST_ASSERT_EQUAL_INT(CDS_OK, grow.status);
    TEST_ASSERT_EACH_EQUAL_UINT8(0xa5, grow.ptr, 16);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_allocator_free(heap, grow.ptr));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_heap_allocation_failure_and_recovery);
    RUN_TEST(test_heap_resize_failure_preserves_live_allocation);
    return UNITY_END();
}
