#include "buffer.h"
#include "unity.h"

#include <string.h>

void setUp(void) {}
void tearDown(void) {}

static void test_independent_writable_buffers(void)
{
    cds_buffer_return_t a = cds_buffer_create(1, NULL);
    cds_buffer_return_t b = cds_buffer_create(257, NULL);
    TEST_ASSERT_EQUAL_INT(CDS_OK, a.status);
    TEST_ASSERT_EQUAL_INT(CDS_OK, b.status);
    TEST_ASSERT_NOT_NULL(a.buffer);
    TEST_ASSERT_NOT_NULL(b.buffer);
    TEST_ASSERT_NOT_NULL(a.buffer->buffer);
    TEST_ASSERT_NOT_NULL(b.buffer->buffer);
    TEST_ASSERT_EQUAL_UINT(1, a.buffer->size);
    TEST_ASSERT_EQUAL_UINT(257, b.buffer->size);
    TEST_ASSERT_EQUAL_PTR(cds_allocator_default(), b.buffer->allocator);

    memset(a.buffer->buffer, 0x12, 1);
    memset(b.buffer->buffer, 0xab, 257);
    TEST_ASSERT_EQUAL_HEX8(0x12, *(unsigned char *)a.buffer->buffer);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_buffer_destroy(a.buffer));
    TEST_ASSERT_EQUAL_HEX8(0xab, ((unsigned char *)b.buffer->buffer)[256]);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_buffer_destroy(b.buffer));
}

static void test_zero_size_rejected(void)
{
    cds_buffer_return_t result = cds_buffer_create(0, NULL);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, result.status);
    TEST_ASSERT_NULL(result.buffer);
}

static void test_destroy_null(void)
{
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_buffer_destroy(NULL));
}

static const unsigned char pattern[] = {0x00, 0xff, 0x12, 0x80, 0x45, 0xab};

static cds_buffer_t *create_pattern_buffer(void)
{
    cds_buffer_return_t result = cds_buffer_create(sizeof(pattern), NULL);
    TEST_ASSERT_EQUAL_INT(CDS_OK, result.status);
    TEST_ASSERT_NOT_NULL(result.buffer);
    TEST_ASSERT_NOT_NULL(result.buffer->buffer);
    memcpy(result.buffer->buffer, pattern, sizeof(pattern));
    return result.buffer;
}

static void check_resize(cds_size_t size)
{
    cds_buffer_t *original = create_pattern_buffer();
    cds_buffer_return_t result = cds_buffer_resize(original, size);
    if (result.status != CDS_OK) {
        /* Unity aborts the test at the failed assertion below. */
        TEST_ASSERT_EQUAL_INT(CDS_OK, cds_buffer_destroy(original));
    }
    TEST_ASSERT_EQUAL_INT(CDS_OK, result.status);
    TEST_ASSERT_NOT_NULL(result.buffer);
    TEST_ASSERT_NOT_NULL(result.buffer->buffer);
    TEST_ASSERT_EQUAL_UINT(size, result.buffer->size);
    TEST_ASSERT_EQUAL_PTR(cds_allocator_default(), result.buffer->allocator);
    cds_size_t kept = size < sizeof(pattern) ? size : sizeof(pattern);
    TEST_ASSERT_EQUAL_MEMORY(pattern, result.buffer->buffer, kept);

    unsigned char *bytes = result.buffer->buffer;
    bytes[size - 1] = 0x73;
    TEST_ASSERT_EQUAL_HEX8(0x73, bytes[size - 1]);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_buffer_destroy(result.buffer));
}

static void test_resize_grow(void) { check_resize(257); }
static void test_resize_shrink(void) { check_resize(3); }
static void test_resize_same_size(void) { check_resize(sizeof(pattern)); }

static void test_resize_null(void)
{
    cds_buffer_return_t result = cds_buffer_resize(NULL, 8);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, result.status);
}

static void test_resize_zero_preserves_original(void)
{
    cds_buffer_t *original = create_pattern_buffer();
    void *data = original->buffer;
    cds_buffer_return_t result = cds_buffer_resize(original, 0);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, result.status);
    TEST_ASSERT_EQUAL_PTR(data, original->buffer);
    TEST_ASSERT_EQUAL_UINT(sizeof(pattern), original->size);
    TEST_ASSERT_EQUAL_MEMORY(pattern, original->buffer, sizeof(pattern));
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_buffer_destroy(original));
}

static void test_zeroed_bytes(void)
{
    unsigned char zeros[513] = {0};
    cds_buffer_return_t r = cds_buffer_create_zeroed(sizeof zeros, NULL);
    TEST_ASSERT_EQUAL_INT(CDS_OK, r.status);
    TEST_ASSERT_EQUAL_MEMORY(zeros, r.buffer->buffer, sizeof zeros);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_buffer_destroy(r.buffer));
}

static void test_zeroed_rejects_empty(void)
{
    cds_buffer_return_t r = cds_buffer_create_zeroed(0, NULL);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, r.status);
    TEST_ASSERT_NULL(r.buffer);
}

static void test_resize_sequence(void)
{
    unsigned char expected[257] = {0};
    cds_buffer_return_t r = cds_buffer_create_zeroed(1, NULL);
    TEST_ASSERT_EQUAL_INT(CDS_OK, r.status);
    for (size_t step = 0; step < 1024; ++step) {
        size_t size = 1 + (step * 73) % sizeof expected;
        r = cds_buffer_resize(r.buffer, size);
        TEST_ASSERT_EQUAL_INT(CDS_OK, r.status);
        TEST_ASSERT_EQUAL_UINT(size, r.buffer->size);
        TEST_ASSERT_EQUAL_MEMORY(expected, r.buffer->buffer, size);
        memset(expected + size, 0, sizeof expected - size);
        expected[size - 1] = (unsigned char)step;
        ((unsigned char *)r.buffer->buffer)[size - 1] = expected[size - 1];
    }
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_buffer_destroy(r.buffer));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_independent_writable_buffers);
    RUN_TEST(test_zero_size_rejected);
    RUN_TEST(test_destroy_null);
    RUN_TEST(test_resize_grow);
    RUN_TEST(test_resize_shrink);
    RUN_TEST(test_resize_same_size);
    RUN_TEST(test_resize_null);
    RUN_TEST(test_resize_zero_preserves_original);
    RUN_TEST(test_zeroed_bytes);
    RUN_TEST(test_zeroed_rejects_empty);
    RUN_TEST(test_resize_sequence);
    return UNITY_END();
}
