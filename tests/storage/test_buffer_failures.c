#include "storage/buffer.h"
#include "unity.h"

static unsigned calls, fail_at, frees;
static _Alignas(max_align_t) cds_buffer_t metadata;
static _Alignas(max_align_t) unsigned char data[8];

static cds_alloc_result_t tracked_alloc(void *context, cds_size_t size,
                                        cds_size_t alignment)
{
    (void)context;
    (void)alignment;
    calls++;
    TEST_ASSERT_EQUAL_UINT(calls == 1 ? sizeof(metadata) : sizeof(data), size);
    if (calls == fail_at) {
        return (cds_alloc_result_t){CDS_ERROR_OUT_OF_MEMORY, NULL};
    }
    return (cds_alloc_result_t){CDS_OK, calls == 1 ? (void *)&metadata : data};
}

static cds_status_t tracked_free(void *context, void *ptr)
{
    (void)context;
    if (fail_at == 0 && frees == 0) {
        TEST_ASSERT_EQUAL_PTR(data, ptr);
    } else {
        TEST_ASSERT_EQUAL_PTR(&metadata, ptr);
    }
    frees++;
    return CDS_OK;
}

const cds_allocator_t *cds_test_buffer_allocator(void)
{
    static cds_allocator_t allocator;
    allocator = *cds_allocator_default();
    allocator.alloc = tracked_alloc;
    allocator.free = tracked_free;
    return &allocator;
}

void setUp(void)
{
    calls = fail_at = frees = 0;
}

void tearDown(void) {}

static void check_failure(unsigned attempt)
{
    fail_at = attempt;
    cds_buffer_return_t result = cds_buffer_create(sizeof(data));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, result.status);
    TEST_ASSERT_NULL(result.buffer);
    TEST_ASSERT_EQUAL_UINT(attempt, calls);
    TEST_ASSERT_EQUAL_UINT(attempt - 1, frees);
}

static void test_metadata_failure(void) { check_failure(1); }
static void test_data_failure_releases_metadata(void) { check_failure(2); }

static void test_destroy_releases_data_then_metadata(void)
{
    cds_buffer_return_t result = cds_buffer_create(sizeof(data));
    TEST_ASSERT_EQUAL_INT(CDS_OK, result.status);
    TEST_ASSERT_EQUAL_PTR(&metadata, result.buffer);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_buffer_destroy(result.buffer));
    TEST_ASSERT_EQUAL_UINT(2, frees);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_metadata_failure);
    RUN_TEST(test_data_failure_releases_metadata);
    RUN_TEST(test_destroy_releases_data_then_metadata);
    return UNITY_END();
}
