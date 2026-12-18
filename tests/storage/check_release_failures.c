#include "array.h"
#include "unity.h"
#include <string.h>

static unsigned live, attempts, reject_at;
static cds_allocator_t allocator;

static cds_alloc_result_t allocate(void *context, size_t size, size_t alignment)
{
    (void)context;
    cds_alloc_result_t r = cds_allocator_alloc_aligned(cds_allocator_default(), size, alignment);
    if (r.status == CDS_OK) ++live;
    return r;
}

static cds_status_t release(void *context, void *ptr)
{
    (void)context;
    if (++attempts == reject_at) return CDS_ERROR_INVALID_ARGUMENT;
    cds_status_t status = cds_allocator_free(cds_allocator_default(), ptr);
    if (status == CDS_OK) --live;
    return status;
}

void setUp(void)
{
    live = attempts = reject_at = 0;
    allocator = *cds_allocator_default();
    allocator.alloc = allocate;
    allocator.free = release;
}

void tearDown(void)
{
    TEST_ASSERT_EQUAL_UINT(0, live);
}

static void test_resize_avoids_separate_release(void)
{
    cds_buffer_return_t original = cds_buffer_create(4, &allocator);
    TEST_ASSERT_EQUAL_INT(CDS_OK, original.status);
    memcpy(original.buffer->buffer, "abcd", 4);
    reject_at = 1;
    cds_buffer_return_t resized = cds_buffer_resize(original.buffer, 8);
    TEST_ASSERT_EQUAL_INT(CDS_OK, resized.status);
    TEST_ASSERT_EQUAL_PTR(original.buffer, resized.buffer);
    TEST_ASSERT_EQUAL_MEMORY("abcd\0\0\0\0", resized.buffer->buffer, 8);
    TEST_ASSERT_EQUAL_UINT(0, attempts);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_buffer_destroy(resized.buffer));
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_buffer_destroy(resized.buffer));
}

static void test_retry_buffer_metadata(void)
{
    cds_buffer_return_t result = cds_buffer_create(8, &allocator);
    TEST_ASSERT_EQUAL_INT(CDS_OK, result.status);
    reject_at = 2;
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_buffer_destroy(result.buffer));
    TEST_ASSERT_EQUAL_UINT(1, live);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_buffer_destroy(result.buffer));
    TEST_ASSERT_EQUAL_UINT(3, attempts);
}

static void check_array_retry(unsigned step)
{
    cds_array_return_t result = cds_array_create(1, 4, &allocator);
    TEST_ASSERT_EQUAL_INT(CDS_OK, result.status);
    reject_at = step;
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_array_destroy(result.array));
    TEST_ASSERT_EQUAL_UINT(4 - step, live);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_array_destroy(result.array));
    TEST_ASSERT_EQUAL_UINT(4, attempts);
}

static void test_retry_data(void) { check_array_retry(1); }
static void test_retry_nested_metadata(void) { check_array_retry(2); }
static void test_retry_array_metadata(void) { check_array_retry(3); }

static void test_retry_empty_array(void)
{
    cds_array_return_t result = cds_array_create(0, 4, &allocator);
    TEST_ASSERT_EQUAL_INT(CDS_OK, result.status);
    reject_at = 1;
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_array_destroy(result.array));
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_array_destroy(result.array));
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_array_destroy(NULL));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_resize_avoids_separate_release);
    RUN_TEST(test_retry_buffer_metadata);
    RUN_TEST(test_retry_data);
    RUN_TEST(test_retry_nested_metadata);
    RUN_TEST(test_retry_array_metadata);
    RUN_TEST(test_retry_empty_array);
    return UNITY_END();
}
