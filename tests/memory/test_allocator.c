#include "allocator.h"
#include "unity.h"

#include <string.h>

typedef struct {
    _Alignas(max_align_t) cds_byte_t bytes[16];
    cds_size_t size;
    cds_size_t alignment;
    unsigned calls;
} mock_state_t;

void setUp(void) {}
void tearDown(void) {}

static cds_alloc_result_t mock_alloc(
    void *context, cds_size_t size, cds_size_t alignment
)
{
    mock_state_t *state = context;
    state->calls++;
    state->size = size;
    state->alignment = alignment;
    return (cds_alloc_result_t){CDS_OK, state->bytes};
}

static cds_alloc_result_t mock_realloc(
    void *context, void *ptr, cds_size_t old_size,
    cds_size_t new_size, cds_size_t alignment
)
{
    mock_state_t *state = context;
    state->calls++;
    TEST_ASSERT_EQUAL_PTR(state->bytes, ptr);
    TEST_ASSERT_EQUAL_UINT(6, old_size);
    TEST_ASSERT_EQUAL_UINT(8, new_size);
    TEST_ASSERT_EQUAL_UINT(1, alignment);
    return (cds_alloc_result_t){CDS_ERROR_OUT_OF_MEMORY, NULL};
}

static cds_status_t mock_free(void *context, void *ptr)
{
    mock_state_t *state = context;
    state->calls++;
    TEST_ASSERT_EQUAL_PTR(state->bytes, ptr);
    return CDS_OK;
}

static void test_custom_dispatch(void)
{
    mock_state_t state = {0};
    const cds_allocator_t allocator = {&state, mock_alloc, mock_realloc, mock_free};

    cds_alloc_result_t result = cds_allocator_alloc(&allocator, 6);
    TEST_ASSERT_EQUAL_INT(CDS_OK, result.status);
    TEST_ASSERT_EQUAL_PTR(state.bytes, result.ptr);
    TEST_ASSERT_EQUAL_UINT(6, state.size);
    TEST_ASSERT_EQUAL_UINT(_Alignof(max_align_t), state.alignment);

    memset(state.bytes, 0xff, sizeof(state.bytes));
    result = cds_allocator_calloc_aligned(&allocator, 2, 3, 1);
    TEST_ASSERT_EQUAL_INT(CDS_OK, result.status);
    TEST_ASSERT_EQUAL_PTR(state.bytes, result.ptr);
    TEST_ASSERT_EQUAL_UINT(6, state.size);
    TEST_ASSERT_EQUAL_UINT(1, state.alignment);
    TEST_ASSERT_EACH_EQUAL_UINT8(0, state.bytes, 6);
    TEST_ASSERT_EACH_EQUAL_UINT8(0xff, state.bytes + 6, sizeof(state.bytes) - 6);

    state.bytes[0] = 42;
    result = cds_allocator_realloc_aligned(&allocator, state.bytes, 6, 8, 1);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, result.status);
    TEST_ASSERT_NULL(result.ptr);
    TEST_ASSERT_EQUAL_UINT8(42, state.bytes[0]);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_allocator_free(&allocator, state.bytes));
    TEST_ASSERT_EQUAL_UINT(4, state.calls);
}

static void test_validation_and_no_op(void)
{
    mock_state_t state = {0};
    const cds_allocator_t allocator = {&state, mock_alloc, mock_realloc, mock_free};
    const cds_allocator_t incomplete = {&state, mock_alloc, NULL, mock_free};

    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT,
                          cds_allocator_alloc(&incomplete, 1).status);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT,
                          cds_allocator_alloc(&allocator, 0).status);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT,
                          cds_allocator_alloc_aligned(&allocator, 1, 3).status);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT,
                          cds_allocator_calloc(&allocator, 0, 1).status);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OVERFLOW,
                          cds_allocator_calloc(&allocator, SIZE_MAX, 2).status);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT,
                          cds_allocator_realloc(&allocator, NULL, 1, 1).status);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_allocator_free(NULL, NULL));
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_allocator_free(&allocator, NULL));

    cds_alloc_result_t result = cds_allocator_realloc(&allocator, state.bytes, 1, 1);
    TEST_ASSERT_EQUAL_INT(CDS_OK, result.status);
    TEST_ASSERT_EQUAL_PTR(state.bytes, result.ptr);
    TEST_ASSERT_EQUAL_UINT(0, state.calls);
}

static void test_heap_resize_preserves_prefix(void)
{
    const cds_allocator_t *heap = cds_allocator_default();

    for (cds_size_t alignment = 1; alignment <= _Alignof(max_align_t); alignment *= 2) {
        cds_alloc_result_t result = cds_allocator_alloc_aligned(heap, 8, alignment);
        TEST_ASSERT_EQUAL_INT(CDS_OK, result.status);
        TEST_ASSERT_TRUE((uintptr_t)result.ptr % alignment == 0);
        memset(result.ptr, 42, 8);

        result = cds_allocator_realloc_aligned(heap, result.ptr, 8, 16, alignment);
        TEST_ASSERT_EQUAL_INT(CDS_OK, result.status);
        TEST_ASSERT_TRUE((uintptr_t)result.ptr % alignment == 0);
        TEST_ASSERT_EACH_EQUAL_UINT8(42, result.ptr, 8);

        result = cds_allocator_realloc_aligned(heap, result.ptr, 16, 4, alignment);
        TEST_ASSERT_EQUAL_INT(CDS_OK, result.status);
        TEST_ASSERT_TRUE((uintptr_t)result.ptr % alignment == 0);
        TEST_ASSERT_EACH_EQUAL_UINT8(42, result.ptr, 4);
        TEST_ASSERT_EQUAL_INT(CDS_OK, cds_allocator_free(heap, result.ptr));
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_custom_dispatch);
    RUN_TEST(test_validation_and_no_op);
    RUN_TEST(test_heap_resize_preserves_prefix);
    return UNITY_END();
}
