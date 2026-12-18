#include "span.h"
#include "unity.h"

void setUp(void) {}
void tearDown(void) {}

static void test_views_share_storage(void)
{
    int data[] = {1, 2, 3};
    cds_span_t s = cds_span_create(data, 3, sizeof(int));
    cds_span_const_t c = cds_span_as_const(s);
    TEST_ASSERT_EQUAL_PTR(data, cds_span_data(s));
    TEST_ASSERT_EQUAL_PTR(data, cds_span_const_data(c));
    TEST_ASSERT_EQUAL_UINT(3, cds_span_count(s));
    TEST_ASSERT_EQUAL_UINT(3, cds_span_const_count(c));
    TEST_ASSERT_EQUAL_UINT(sizeof(int), cds_span_element_size(s));
    TEST_ASSERT_EQUAL_UINT(sizeof(int), cds_span_const_element_size(c));
    TEST_ASSERT_EQUAL_UINT(sizeof(data), cds_span_size_bytes(s));
    TEST_ASSERT_EQUAL_UINT(sizeof(data), cds_span_const_size_bytes(c));
    TEST_ASSERT_FALSE(cds_span_is_empty(s));
    TEST_ASSERT_FALSE(cds_span_const_is_empty(c));
    TEST_ASSERT_EQUAL_PTR(data, cds_span_front(s));
    TEST_ASSERT_EQUAL_PTR(data, cds_span_const_front(c));
    TEST_ASSERT_EQUAL_PTR(data + 2, cds_span_back(s));
    TEST_ASSERT_EQUAL_PTR(data + 2, cds_span_const_back(c));
    *(int *)cds_span_at(s, 1) = 42;
    TEST_ASSERT_EQUAL_INT(42, *(const int *)cds_span_const_at(c, 1));
    TEST_ASSERT_NULL(cds_span_at(s, 3));
    TEST_ASSERT_NULL(cds_span_const_at(c, SIZE_MAX));
}

static void test_slices_and_fill(void)
{
    int data[] = {1, 256, 3, 4};
    cds_span_t s = cds_span_create(data, 4, sizeof(int));
    cds_span_t mid = cds_span_subspan(s, 1, 2);
    cds_span_const_t c = cds_span_const_subspan(cds_span_as_const(s), 1, 2);
    TEST_ASSERT_EQUAL_PTR(data + 1, c.data);
    TEST_ASSERT_EQUAL_UINT(2, c.count);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_span_fill(mid, data + 1));
    TEST_ASSERT_EQUAL_INT(256, data[2]);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_span_zero(mid));
    int expected[] = {1, 0, 0, 4};
    TEST_ASSERT_EQUAL_INT_ARRAY(expected, data, 4);
    TEST_ASSERT_NULL(cds_span_subspan(s, 1, SIZE_MAX).data);
    TEST_ASSERT_NULL(cds_span_const_subspan(c, SIZE_MAX, 0).data);
    TEST_ASSERT_EQUAL_PTR(data + 4, cds_span_subspan(s, 4, 0).data);
}

static void test_copy_and_equality(void)
{
    unsigned char data[] = {1, 2, 3, 4, 5};
    const unsigned char expected[] = {1, 1, 2, 3, 5};
    cds_span_t dst = cds_span_create(data + 1, 4, 1);
    cds_span_const_t src = cds_span_const_create(data, 3, 1);
    cds_span_const_t all = cds_span_const_create(data, 5, 1);
    cds_span_const_t other = cds_span_const_create(expected, 5, 1);
    TEST_ASSERT_FALSE(cds_span_equals(all, other));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_BOUNDS, cds_span_copy(dst, all));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT,
                          cds_span_copy(dst, cds_span_const_create(data, 2, 2)));
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_span_copy(dst, src));
    TEST_ASSERT_TRUE(cds_span_equals(all, other));
    TEST_ASSERT_FALSE(cds_span_equals(all, src));
}

static void test_empty_and_invalid_spans(void)
{
    int value = 7;
    cds_span_t empty = {0};
    TEST_ASSERT_TRUE(cds_span_is_empty(empty));
    TEST_ASSERT_TRUE(cds_span_const_is_empty(cds_span_as_const(empty)));
    TEST_ASSERT_NULL(cds_span_front(empty));
    TEST_ASSERT_NULL(cds_span_back(empty));
    TEST_ASSERT_NULL(cds_span_const_back(cds_span_as_const(empty)));
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_span_zero(empty));
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_span_fill(empty, NULL));
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_span_copy(empty, cds_span_as_const(empty)));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_span_zero(cds_span_create(NULL, 1, 1)));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_span_zero(cds_span_create(&value, 1, 0)));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_span_fill(cds_span_create(&value, 1, sizeof(value)), NULL));
    cds_span_t huge = cds_span_create(&value, SIZE_MAX, 2);
    TEST_ASSERT_EQUAL_UINT(0, cds_span_size_bytes(huge));
    TEST_ASSERT_NULL(cds_span_at(huge, 1));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OVERFLOW, cds_span_zero(huge));
    TEST_ASSERT_EQUAL_INT(7, value);
}

static void test_all_slice_boundaries(void)
{
    unsigned char data[27] = {0};
    cds_span_t s = cds_span_create(data, 9, 3);
    for (size_t offset = 0; offset <= 10; ++offset) {
        for (size_t n = 0; n <= 10; ++n) {
            cds_span_t m = cds_span_subspan(s, offset, n);
            cds_span_const_t c = cds_span_const_subspan(cds_span_as_const(s), offset, n);
            bool valid = offset + n <= 9;
            TEST_ASSERT_EQUAL_PTR(valid ? data + offset * 3 : NULL, m.data);
            TEST_ASSERT_EQUAL_PTR(m.data, c.data);
            TEST_ASSERT_EQUAL_UINT(valid ? n : 0, m.count);
            TEST_ASSERT_EQUAL_UINT(m.count, c.count);
            TEST_ASSERT_EQUAL_UINT(valid ? 3 : 0, c.element_size);
            TEST_ASSERT_EQUAL_UINT(c.element_size, m.element_size);
            TEST_ASSERT_NULL(cds_span_at(m, n));
            TEST_ASSERT_NULL(cds_span_const_at(c, SIZE_MAX));
        }
    }
}

static void test_overlapping_copies_both_directions(void)
{
    for (size_t from = 0; from <= 4; ++from) {
        for (size_t to = 0; to <= 4; ++to) {
            unsigned char data[24], expected[24];
            for (size_t i = 0; i < 24; ++i) data[i] = expected[i] = (unsigned char)i;
            for (size_t i = 0; i < 12; ++i) expected[to * 3 + i] = data[from * 3 + i];
            cds_span_t s = cds_span_create(data, 8, 3);
            cds_span_const_t src = cds_span_as_const(cds_span_subspan(s, from, 4));
            TEST_ASSERT_EQUAL_INT(CDS_OK, cds_span_copy(cds_span_subspan(s, to, 4), src));
            TEST_ASSERT_EQUAL_MEMORY(expected, data, 24);
        }
    }
}

static void test_invalid_spans_do_not_write(void)
{
    unsigned char data[] = {1, 2, 3};
    const unsigned char expected[] = {1, 2, 3};
    cds_span_t s = cds_span_create(data, 3, 1);
    cds_span_t invalid[] = {{NULL, 3, 1}, {data, 3, 0}, {data, SIZE_MAX / 2 + 1, 2}};
    for (size_t i = 0; i < 3; ++i) {
        cds_status_t error = i == 2 ? CDS_ERROR_OVERFLOW : CDS_ERROR_INVALID_ARGUMENT;
        cds_span_const_t bad = cds_span_as_const(invalid[i]);
        TEST_ASSERT_EQUAL_INT(error, cds_span_copy(s, bad));
        TEST_ASSERT_EQUAL_INT(error, cds_span_copy(invalid[i], cds_span_as_const(s)));
        TEST_ASSERT_EQUAL_INT(error, cds_span_fill(invalid[i], data));
        TEST_ASSERT_FALSE(cds_span_equals(bad, bad));
        TEST_ASSERT_NULL(cds_span_const_front(bad));
        TEST_ASSERT_NULL(cds_span_const_back(bad));
        TEST_ASSERT_NULL(cds_span_subspan(invalid[i], 0, 1).data);
        TEST_ASSERT_EQUAL_MEMORY(expected, data, 3);
    }
}

static void test_nested_slice_only_changes_interior(void)
{
    unsigned char data[] = {1, 2, 3, 4, 5, 6, 7, 8};
    unsigned char expected[] = {1, 2, 4, 5, 4, 5, 7, 8};
    cds_span_t outer = cds_span_create(data, 4, 2);
    cds_span_t inner = cds_span_subspan(cds_span_subspan(outer, 1, 3), 0, 2);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_span_fill(inner, data + 3));
    TEST_ASSERT_EQUAL_MEMORY(expected, data, 8);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_views_share_storage);
    RUN_TEST(test_slices_and_fill);
    RUN_TEST(test_copy_and_equality);
    RUN_TEST(test_empty_and_invalid_spans);
    RUN_TEST(test_all_slice_boundaries);
    RUN_TEST(test_overlapping_copies_both_directions);
    RUN_TEST(test_invalid_spans_do_not_write);
    RUN_TEST(test_nested_slice_only_changes_interior);
    return UNITY_END();
}
