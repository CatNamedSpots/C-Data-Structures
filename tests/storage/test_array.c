#include "array.h"
#include "unity.h"

static unsigned calls, fail_at, frees;
static cds_allocator_t allocator;

static cds_alloc_result_t tracked_alloc(void *context, cds_size_t size, cds_size_t alignment)
{
    (void)context;
    if (++calls == fail_at) {
        return (cds_alloc_result_t){CDS_ERROR_OUT_OF_MEMORY, NULL};
    }
    return cds_allocator_alloc_aligned(cds_allocator_default(), size, alignment);
}

static cds_status_t tracked_free(void *context, void *ptr)
{
    (void)context;
    frees++;
    return cds_allocator_free(cds_allocator_default(), ptr);
}

void setUp(void)
{
    calls = frees = fail_at = 0;
    allocator = *cds_allocator_default();
    allocator.alloc = tracked_alloc;
    allocator.free = tracked_free;
}

void tearDown(void) {}

static void test_custom_array(void)
{
    cds_array_return_t result = cds_array_create_zeroed(4, sizeof(int), &allocator);
    TEST_ASSERT_EQUAL_INT(CDS_OK, result.status);
    TEST_ASSERT_EQUAL_UINT(3, calls);
    TEST_ASSERT_EQUAL_UINT(4, cds_array_count(result.array));
    TEST_ASSERT_EQUAL_INT(0, *(const int *)cds_array_const_at(result.array, 3));
    int value = 42;
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_array_set(result.array, 3, &value));
    cds_array_return_t copy = cds_array_clone(result.array, NULL);
    TEST_ASSERT_EQUAL_INT(CDS_OK, copy.status);
    TEST_ASSERT_EQUAL_UINT(3, calls);
    TEST_ASSERT_TRUE(cds_array_equals(result.array, copy.array));
    cds_array_destroy(result.array);
    TEST_ASSERT_EQUAL_UINT(3, frees);
    TEST_ASSERT_EQUAL_INT(value, *(int *)cds_array_at(copy.array, 3));
    cds_array_destroy(copy.array);
}

static void test_rollback(void)
{
    for (fail_at = 1; fail_at <= 3; fail_at++) {
        calls = frees = 0;
        cds_array_return_t result = cds_array_create(2, 4, &allocator);
        TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, result.status);
        TEST_ASSERT_NULL(result.array);
        TEST_ASSERT_EQUAL_UINT(fail_at - 1, frees);
    }
}

static void test_sizes(void)
{
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OVERFLOW, cds_array_create(SIZE_MAX, 2, &allocator).status);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_array_create(2, 0, &allocator).status);
    TEST_ASSERT_EQUAL_UINT(0, calls);
    cds_array_return_t empty = cds_array_create(0, 4, &allocator);
    TEST_ASSERT_EQUAL_INT(CDS_OK, empty.status);
    TEST_ASSERT_TRUE(cds_array_is_empty(empty.array));
    TEST_ASSERT_NULL(cds_array_at(empty.array, 0));
    cds_array_destroy(empty.array);
    TEST_ASSERT_EQUAL_UINT(1, frees);
}

static void test_resize_preserves_allocator(void)
{
    cds_buffer_return_t original = cds_buffer_create(8, &allocator);
    TEST_ASSERT_EQUAL_INT(CDS_OK, original.status);
    cds_buffer_return_t resized = cds_buffer_resize(original.buffer, 16);
    TEST_ASSERT_EQUAL_INT(CDS_OK, resized.status);
    TEST_ASSERT_EQUAL_PTR(&allocator, resized.buffer->allocator);
    cds_buffer_destroy(resized.buffer);
    TEST_ASSERT_EQUAL_UINT(calls, frees);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_custom_array);
    RUN_TEST(test_rollback);
    RUN_TEST(test_sizes);
    RUN_TEST(test_resize_preserves_allocator);
    return UNITY_END();
}
