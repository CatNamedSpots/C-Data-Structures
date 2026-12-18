#include "arena.h"
#include <string.h>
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

static cds_alloc_result_t reject_resize(void *context, void *ptr, size_t old_size,
                                        size_t new_size, size_t alignment)
{
    (void)context;
    (void)ptr;
    (void)old_size;
    (void)new_size;
    (void)alignment;
    return (cds_alloc_result_t){CDS_ERROR_OUT_OF_MEMORY, NULL};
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

static cds_array_t *zeroed(size_t count, size_t width)
{
    cds_array_return_t result = cds_array_create_zeroed(count, width, NULL);
    TEST_ASSERT_EQUAL_INT(CDS_OK, result.status);
    TEST_ASSERT_NOT_NULL(result.array);
    return result.array;
}

static void test_null_handles(void)
{
    unsigned char v = 1;
    cds_array_destroy(NULL);
    TEST_ASSERT_NULL(cds_array_at(NULL, 0));
    TEST_ASSERT_NULL(cds_array_const_at(NULL, 0));
    TEST_ASSERT_EQUAL_UINT(0, cds_array_size_bytes(NULL));
    TEST_ASSERT_EQUAL_UINT(0, cds_array_count(NULL));
    TEST_ASSERT_EQUAL_UINT(0, cds_array_element_size(NULL));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_array_clone(NULL, NULL).status);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_array_zero(NULL));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_array_fill(NULL, &v));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_array_set(NULL, 0, &v));
}

static void test_empty_clone_preserves_shape(void)
{
    cds_array_t *a = zeroed(0, 7);
    cds_array_return_t b = cds_array_clone(a, &allocator);
    TEST_ASSERT_EQUAL_INT(CDS_OK, b.status);
    TEST_ASSERT_TRUE(cds_array_equals(a, b.array));
    TEST_ASSERT_EQUAL_UINT(7, cds_array_as_const_span(b.array).element_size);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_array_zero(a));
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_array_copy(a, b.array));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_BOUNDS, cds_array_set(a, 0, "abcdef"));
    cds_array_destroy(a);
    cds_array_destroy(b.array);
    TEST_ASSERT_EQUAL_UINT(calls, frees);
}

static void test_invalid_writes_leave_bytes_unchanged(void)
{
    cds_array_t *a = zeroed(2, 3);
    unsigned char zeros[6] = {0};
    TEST_ASSERT_NULL(cds_array_at(a, 2));
    TEST_ASSERT_NULL(cds_array_const_at(a, SIZE_MAX));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_BOUNDS, cds_array_set(a, SIZE_MAX, "abc"));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_BOUNDS, cds_array_set(a, 2, "abc"));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_array_set(a, 1, NULL));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_array_fill(a, NULL));
    TEST_ASSERT_EQUAL_MEMORY(zeros, cds_array_at(a, 0), sizeof zeros);
    cds_array_destroy(a);
}

static void test_copy_requires_matching_shape(void)
{
    cds_array_t *a = zeroed(4, 2);
    cds_array_t *b = zeroed(2, 4);
    cds_array_t *c = zeroed(3, 2);
    TEST_ASSERT_FALSE(cds_array_equals(a, b));
    TEST_ASSERT_FALSE(cds_array_equals(a, c));
    TEST_ASSERT_FALSE(cds_array_equals(a, NULL));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_array_copy(a, NULL));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_array_copy(NULL, a));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_array_copy(a, b));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_array_copy(a, c));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_array_copy(c, a));
    cds_array_destroy(a);
    cds_array_destroy(b);
    cds_array_destroy(c);
}

static void test_span_mutation_and_aliasing(void)
{
    cds_array_t *a = zeroed(3, 3);
    cds_span_t s = cds_array_as_span(a);
    cds_span_const_t view = cds_array_as_const_span(a);
    TEST_ASSERT_EQUAL_PTR(s.data, view.data);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_span_fill(s, "abc"));
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_array_set(a, 0, (unsigned char *)s.data + 1));
    TEST_ASSERT_EQUAL_MEMORY("bcaabcabc", view.data, 9);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_array_fill(a, (unsigned char *)s.data + 2));
    TEST_ASSERT_EQUAL_MEMORY("aabaabaab", view.data, 9);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_array_copy(a, a));
    TEST_ASSERT_EQUAL_MEMORY("aabaabaab", view.data, 9);
    cds_array_destroy(a);
}

static void test_clone_failure_keeps_source(void)
{
    cds_array_t *a = zeroed(2, 3);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_array_fill(a, "xyz"));
    for (fail_at = 1; fail_at <= 3; ++fail_at) {
        calls = frees = 0;
        cds_array_return_t b = cds_array_clone(a, &allocator);
        TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, b.status);
        TEST_ASSERT_NULL(b.array);
        TEST_ASSERT_EQUAL_UINT(fail_at - 1, frees);
        TEST_ASSERT_EQUAL_MEMORY("xyzxyz", cds_array_at(a, 0), 6);
    }
    cds_array_destroy(a);
}

static void test_zeroed_rollback(void)
{
    for (fail_at = 1; fail_at <= 3; ++fail_at) {
        calls = frees = 0;
        cds_array_return_t a = cds_array_create_zeroed(1, 1, &allocator);
        TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, a.status);
        TEST_ASSERT_NULL(a.array);
        TEST_ASSERT_EQUAL_UINT(fail_at - 1, frees);
    }
}

static void test_invalid_allocator(void)
{
    allocator.free = NULL;
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_array_create(3, 1, &allocator).status);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_buffer_create(8, &allocator).status);
    TEST_ASSERT_EQUAL_UINT(0, calls);
}

static void test_resize_data_failure_preserves_buffer(void)
{
    allocator.realloc = reject_resize;
    cds_buffer_return_t a = cds_buffer_create(3, &allocator);
    TEST_ASSERT_EQUAL_INT(CDS_OK, a.status);
    memcpy(a.buffer->buffer, "abc", 3);

    cds_buffer_return_t b = cds_buffer_resize(a.buffer, 100);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, b.status);
    TEST_ASSERT_NULL(b.buffer);
    TEST_ASSERT_EQUAL_UINT(0, frees);
    TEST_ASSERT_EQUAL_MEMORY("abc", a.buffer->buffer, 3);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_buffer_destroy(a.buffer));
    TEST_ASSERT_EQUAL_UINT(2, frees);
}

static void test_arena_clone_survives_reset(void)
{
    cds_arena_config_t config = {.capacity = 1024};
    cds_arena_result_t arena = cds_arena_create(&config);
    TEST_ASSERT_EQUAL_INT(CDS_OK, arena.status);
    const cds_allocator_t *local = cds_arena_get_allocator(arena.ptr);
    cds_array_return_t a = cds_array_create(4, 3, local);
    TEST_ASSERT_EQUAL_INT(CDS_OK, a.status);
    TEST_ASSERT_TRUE(cds_arena_used(arena.ptr) >= 12);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_array_fill(a.array, "xyz"));
    cds_array_return_t b = cds_array_clone(a.array, NULL);
    TEST_ASSERT_EQUAL_INT(CDS_OK, b.status);
    cds_array_destroy(a.array);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_arena_reset(arena.ptr));
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_arena_destroy(arena.ptr));
    TEST_ASSERT_EQUAL_MEMORY("xyzxyzxyzxyz", cds_array_at(b.array, 0), 12);
    cds_array_destroy(b.array);
}

static void test_arena_exhaustion_and_reuse(void)
{
    cds_arena_config_t config = {.capacity = 512};
    cds_arena_result_t arena = cds_arena_create(&config);
    TEST_ASSERT_EQUAL_INT(CDS_OK, arena.status);
    const cds_allocator_t *local = cds_arena_get_allocator(arena.ptr);
    cds_array_return_t a = cds_array_create(513, 1, local);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, a.status);
    TEST_ASSERT_NULL(a.array);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_arena_reset(arena.ptr));
    a = cds_array_create_zeroed(1, 1, local);
    TEST_ASSERT_EQUAL_INT(CDS_OK, a.status);
    cds_array_destroy(a.array);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_arena_destroy(arena.ptr));
}

static void test_array_against_byte_model(void)
{
    unsigned char expected[31 * 17], value[17];
    for (size_t width = 1; width <= 17; ++width) {
        cds_array_t *a = zeroed(31, width);
        cds_array_t *copy = zeroed(31, width);
        size_t bytes = 31 * width;
        TEST_ASSERT_EQUAL_UINT(bytes, cds_array_size_bytes(a));
        TEST_ASSERT_EQUAL_UINT(width, cds_array_element_size(a));
        TEST_ASSERT_FALSE(cds_array_is_empty(a));
        memset(expected, 0, bytes);
        for (size_t step = 0; step < 256; ++step) {
            size_t index = (step * 13) % 31;
            for (size_t j = 0; j < width; ++j) value[j] = (unsigned char)(step + 7 * j);
            if (step % 47 == 0) {
                TEST_ASSERT_EQUAL_INT(CDS_OK, cds_array_zero(a));
                memset(expected, 0, bytes);
            } else if (step % 23 == 0) {
                TEST_ASSERT_EQUAL_INT(CDS_OK, cds_array_fill(a, value));
                for (size_t j = 0; j < bytes; ++j) expected[j] = value[j % width];
            } else {
                TEST_ASSERT_EQUAL_INT(CDS_OK, cds_array_set(a, index, value));
                memcpy(expected + index * width, value, width);
            }
            TEST_ASSERT_EQUAL_MEMORY(expected, cds_array_as_const_span(a).data, bytes);
            TEST_ASSERT_EQUAL_MEMORY(expected + index * width, cds_array_const_at(a, index), width);
            TEST_ASSERT_EQUAL_INT(CDS_OK, cds_array_copy(copy, a));
            TEST_ASSERT_TRUE(cds_array_equals(a, copy));
            TEST_ASSERT_EQUAL_MEMORY(expected, cds_array_at(copy, 0), bytes);
            *(unsigned char *)cds_array_at(copy, index) ^= 1;
            TEST_ASSERT_FALSE(cds_array_equals(a, copy));
        }
        cds_array_destroy(copy);
        cds_array_destroy(a);
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_custom_array);
    RUN_TEST(test_rollback);
    RUN_TEST(test_sizes);
    RUN_TEST(test_resize_preserves_allocator);
    RUN_TEST(test_null_handles);
    RUN_TEST(test_empty_clone_preserves_shape);
    RUN_TEST(test_invalid_writes_leave_bytes_unchanged);
    RUN_TEST(test_copy_requires_matching_shape);
    RUN_TEST(test_span_mutation_and_aliasing);
    RUN_TEST(test_clone_failure_keeps_source);
    RUN_TEST(test_zeroed_rollback);
    RUN_TEST(test_invalid_allocator);
    RUN_TEST(test_resize_data_failure_preserves_buffer);
    RUN_TEST(test_arena_clone_survives_reset);
    RUN_TEST(test_arena_exhaustion_and_reuse);
    RUN_TEST(test_array_against_byte_model);
    return UNITY_END();
}
