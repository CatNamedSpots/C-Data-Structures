#include "storage/buffer.h"
#include "unity.h"

#include <string.h>

void setUp(void) {}
void tearDown(void) {}

static void test_independent_writable_buffers(void)
{
    cds_buffer_return_t a = cds_buffer_create(1);
    cds_buffer_return_t b = cds_buffer_create(257);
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
    cds_buffer_return_t result = cds_buffer_create(0);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, result.status);
    TEST_ASSERT_NULL(result.buffer);
}

static void test_destroy_null(void)
{
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_buffer_destroy(NULL));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_independent_writable_buffers);
    RUN_TEST(test_zero_size_rejected);
    RUN_TEST(test_destroy_null);
    return UNITY_END();
}
