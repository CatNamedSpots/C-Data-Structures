#include "buffer.h"
#include "unity.h"

static unsigned calls, fail_at, frees;
static unsigned resize_calls;
static unsigned rejected_releases;
static _Alignas(max_align_t) cds_buffer_t metadata;
static _Alignas(max_align_t) unsigned char data[8];

static cds_alloc_result_t tracked_alloc(void *context, cds_size_t size,
                                        cds_size_t alignment)
{
    (void)context;
    (void)alignment;
    calls++;
    if (calls > 2) {
        /* Fail the first replacement allocation, regardless of its size. */
        resize_calls++;
        return (cds_alloc_result_t){CDS_ERROR_OUT_OF_MEMORY, NULL};
    }
    TEST_ASSERT_EQUAL_UINT(calls == 1 ? sizeof(metadata) : sizeof(data), size);
    if (calls == fail_at) {
        return (cds_alloc_result_t){CDS_ERROR_OUT_OF_MEMORY, NULL};
    }
    return (cds_alloc_result_t){CDS_OK, calls == 1 ? (void *)&metadata : data};
}


static cds_alloc_result_t failing_realloc(void *context, void *ptr,
                                         cds_size_t old_size, cds_size_t new_size,
                                         cds_size_t alignment)
{
    (void)context;
    (void)alignment;
    resize_calls++;
    TEST_ASSERT_EQUAL_PTR(data, ptr);
    TEST_ASSERT_EQUAL_UINT(sizeof(data), old_size);
    TEST_ASSERT_EQUAL_UINT(32, new_size);
    return (cds_alloc_result_t){CDS_ERROR_OUT_OF_MEMORY, NULL};
}

static cds_status_t tracked_free(void *context, void *ptr)
{
    (void)context;
    if (rejected_releases) {
        --rejected_releases;
        return CDS_ERROR_INVALID_ARGUMENT;
    }
    if (fail_at == 0 && frees == 0) {
        TEST_ASSERT_EQUAL_PTR(data, ptr);
    } else {
        TEST_ASSERT_EQUAL_PTR(&metadata, ptr);
    }
    frees++;
    return CDS_OK;
}

static const cds_allocator_t *cds_test_buffer_allocator(void)
{
    static cds_allocator_t allocator;
    allocator = *cds_allocator_default();
    allocator.alloc = tracked_alloc;
    allocator.realloc = failing_realloc;
    allocator.free = tracked_free;
    return &allocator;
}

void setUp(void)
{
    calls = fail_at = frees = resize_calls = 0;
    rejected_releases = 0;
}

void tearDown(void) {}

static void check_failure(unsigned attempt)
{
    fail_at = attempt;
    cds_buffer_return_t result = cds_buffer_create(sizeof(data), cds_test_buffer_allocator());
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, result.status);
    TEST_ASSERT_NULL(result.buffer);
    TEST_ASSERT_EQUAL_UINT(attempt, calls);
    TEST_ASSERT_EQUAL_UINT(attempt - 1, frees);
}

static void test_metadata_failure(void) { check_failure(1); }
static void test_data_failure_releases_metadata(void) { check_failure(2); }

static void test_data_failure_retries_rejected_metadata_release(void)
{
    rejected_releases = 1;
    check_failure(2);
    TEST_ASSERT_EQUAL_UINT(0, rejected_releases);
}

static void test_repeated_rollback_failure_reports_cleanup_error(void)
{
    fail_at = 2;
    rejected_releases = 3;
    cds_buffer_return_t result = cds_buffer_create(sizeof(data), cds_test_buffer_allocator());
    TEST_ASSERT_NULL(result.buffer);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, result.status);
    TEST_ASSERT_EQUAL_UINT(1, rejected_releases);
    TEST_ASSERT_EQUAL_UINT(0, frees);
}

static void test_destroy_releases_data_then_metadata(void)
{
    cds_buffer_return_t result = cds_buffer_create(sizeof(data), cds_test_buffer_allocator());
    TEST_ASSERT_EQUAL_INT(CDS_OK, result.status);
    TEST_ASSERT_EQUAL_PTR(&metadata, result.buffer);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_buffer_destroy(result.buffer));
    TEST_ASSERT_EQUAL_UINT(2, frees);
}

static void test_resize_failure_preserves_original(void)
{
    cds_buffer_return_t original = cds_buffer_create(sizeof(data), cds_test_buffer_allocator());
    TEST_ASSERT_EQUAL_INT(CDS_OK, original.status);
    TEST_ASSERT_EQUAL_PTR(&metadata, original.buffer);
    const cds_allocator_t *allocator = metadata.allocator;
    for (unsigned i = 0; i < sizeof(data); i++) {
        data[i] = (unsigned char)(i + 1);
    }

    cds_buffer_return_t result = cds_buffer_resize(original.buffer, 32);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, result.status);
    TEST_ASSERT_EQUAL_UINT(1, resize_calls);
    TEST_ASSERT_EQUAL_UINT(0, frees);
    TEST_ASSERT_EQUAL_PTR(allocator, metadata.allocator);
    TEST_ASSERT_EQUAL_PTR(data, metadata.buffer);
    TEST_ASSERT_EQUAL_UINT(sizeof(data), metadata.size);
    for (unsigned i = 0; i < sizeof(data); i++) {
        TEST_ASSERT_EQUAL_HEX8(i + 1, data[i]);
    }
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_buffer_destroy(original.buffer));
    TEST_ASSERT_EQUAL_UINT(2, frees);
}

static void test_rejected_data_release_can_be_retried(void)
{
    cds_buffer_return_t r = cds_buffer_create(sizeof(data), cds_test_buffer_allocator());
    TEST_ASSERT_EQUAL_INT(CDS_OK, r.status);
    rejected_releases = 1;
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_buffer_destroy(r.buffer));
    TEST_ASSERT_EQUAL_UINT(0, frees);
    TEST_ASSERT_EQUAL_PTR(data, r.buffer->buffer);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_buffer_destroy(r.buffer));
    TEST_ASSERT_EQUAL_UINT(2, frees);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_metadata_failure);
    RUN_TEST(test_data_failure_releases_metadata);
    RUN_TEST(test_data_failure_retries_rejected_metadata_release);
    RUN_TEST(test_repeated_rollback_failure_reports_cleanup_error);
    RUN_TEST(test_destroy_releases_data_then_metadata);
    RUN_TEST(test_resize_failure_preserves_original);
    RUN_TEST(test_rejected_data_release_can_be_retried);
    return UNITY_END();
}
