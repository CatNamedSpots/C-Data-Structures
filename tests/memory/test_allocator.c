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

static void assert_failure(cds_status_t expected, cds_alloc_result_t result)
{
    TEST_ASSERT_EQUAL_INT(expected, result.status);
    TEST_ASSERT_NULL(result.ptr);
}

static void test_every_missing_callback_rejects_all_wrappers(void)
{
    mock_state_t state = {0};
    const cds_allocator_t missing[] = {
        {&state, NULL, mock_realloc, mock_free},
        {&state, mock_alloc, NULL, mock_free},
        {&state, mock_alloc, mock_realloc, NULL}
    };

    for (size_t i = 0; i < sizeof(missing) / sizeof(missing[0]); i++) {
        const cds_allocator_t *allocator = &missing[i];
        assert_failure(CDS_ERROR_INVALID_ARGUMENT, cds_allocator_alloc(allocator, 1));
        assert_failure(CDS_ERROR_INVALID_ARGUMENT, cds_allocator_calloc(allocator, 1, 1));
        assert_failure(CDS_ERROR_INVALID_ARGUMENT,
                       cds_allocator_realloc(allocator, state.bytes, 1, 1));
        TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT,
                              cds_allocator_free(allocator, NULL));
    }
    TEST_ASSERT_EQUAL_UINT(0, state.calls);
}

static void test_invalid_alignment_and_resize_sizes_never_dispatch(void)
{
    mock_state_t state = {0};
    const cds_allocator_t allocator = {&state, mock_alloc, mock_realloc, mock_free};
    const size_t invalid[] = {0, 3, _Alignof(max_align_t) * 2, SIZE_MAX};

    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++) {
        assert_failure(CDS_ERROR_INVALID_ARGUMENT,
                       cds_allocator_alloc_aligned(&allocator, 1, invalid[i]));
        assert_failure(CDS_ERROR_INVALID_ARGUMENT,
                       cds_allocator_calloc_aligned(&allocator, 1, 1, invalid[i]));
        assert_failure(CDS_ERROR_INVALID_ARGUMENT,
                       cds_allocator_realloc_aligned(&allocator, state.bytes, 1, 1, invalid[i]));
    }
    assert_failure(CDS_ERROR_INVALID_ARGUMENT, cds_allocator_calloc(&allocator, 1, 0));
    assert_failure(CDS_ERROR_INVALID_ARGUMENT, cds_allocator_realloc(&allocator, NULL, 0, 1));
    assert_failure(CDS_ERROR_INVALID_ARGUMENT,
                   cds_allocator_realloc(&allocator, state.bytes, 0, 1));
    assert_failure(CDS_ERROR_INVALID_ARGUMENT,
                   cds_allocator_realloc(&allocator, state.bytes, 1, 0));
    TEST_ASSERT_EQUAL_UINT(0, state.calls);
}

static size_t failed_alloc_size;
static size_t failed_alloc_alignment;

static cds_alloc_result_t fail_alloc(void *context, cds_size_t size, cds_size_t alignment)
{
    TEST_ASSERT_NULL(context);
    failed_alloc_size = size;
    failed_alloc_alignment = alignment;
    return (cds_alloc_result_t){CDS_ERROR_OUT_OF_MEMORY, NULL};
}

static cds_status_t fail_free(void *context, void *ptr)
{
    TEST_ASSERT_NULL(context);
    TEST_ASSERT_NOT_NULL(ptr);
    return CDS_ERROR_OUT_OF_BOUNDS;
}

static void test_calloc_boundary_and_callback_failure(void)
{
    const cds_allocator_t allocator = {NULL, fail_alloc, mock_realloc, fail_free};
    cds_byte_t data = 42;

    assert_failure(CDS_ERROR_OUT_OF_MEMORY, cds_allocator_alloc(&allocator, 1));
    TEST_ASSERT_TRUE(failed_alloc_size == 1);
    assert_failure(CDS_ERROR_OVERFLOW, cds_allocator_calloc(&allocator, SIZE_MAX / 2 + 1, 2));
    TEST_ASSERT_TRUE(failed_alloc_size == 1);
    assert_failure(CDS_ERROR_OUT_OF_MEMORY, cds_allocator_calloc(&allocator, SIZE_MAX, 1));
    TEST_ASSERT_TRUE(failed_alloc_size == SIZE_MAX);
    TEST_ASSERT_TRUE(failed_alloc_alignment == _Alignof(max_align_t));
    assert_failure(CDS_ERROR_OUT_OF_MEMORY, cds_allocator_calloc_aligned(&allocator, 3, 5, 1));
    TEST_ASSERT_TRUE(failed_alloc_size == 15);
    TEST_ASSERT_TRUE(failed_alloc_alignment == 1);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_BOUNDS, cds_allocator_free(&allocator, &data));
    TEST_ASSERT_EQUAL_UINT8(42, data);
}

static cds_alloc_result_t record_resize(
    void *context, void *ptr, cds_size_t old_size,
    cds_size_t new_size, cds_size_t alignment
)
{
    mock_state_t *state = context;
    TEST_ASSERT_EQUAL_PTR(state->bytes, ptr);
    TEST_ASSERT_TRUE(state->size == old_size);
    state->calls++;
    state->size = new_size;
    state->alignment = alignment;
    return (cds_alloc_result_t){CDS_OK, ptr};
}

static void test_default_wrappers_forward_alignment_on_success(void)
{
    mock_state_t state = {0};
    const cds_allocator_t allocator = {&state, mock_alloc, record_resize, mock_free};
    memset(state.bytes, 0xff, sizeof(state.bytes));

    cds_alloc_result_t result = cds_allocator_calloc(&allocator, 2, 3);
    TEST_ASSERT_EQUAL_INT(CDS_OK, result.status);
    TEST_ASSERT_EQUAL_PTR(state.bytes, result.ptr);
    TEST_ASSERT_TRUE(state.size == 6);
    TEST_ASSERT_TRUE(state.alignment == _Alignof(max_align_t));
    TEST_ASSERT_EACH_EQUAL_UINT8(0, state.bytes, 6);
    TEST_ASSERT_EQUAL_UINT8(0xff, state.bytes[6]);

    state.alignment = 0;
    result = cds_allocator_realloc(&allocator, result.ptr, 6, 9);
    TEST_ASSERT_EQUAL_INT(CDS_OK, result.status);
    TEST_ASSERT_EQUAL_PTR(state.bytes, result.ptr);
    TEST_ASSERT_TRUE(state.size == 9);
    TEST_ASSERT_TRUE(state.alignment == _Alignof(max_align_t));

    result = cds_allocator_realloc(&allocator, result.ptr, 9, 3);
    TEST_ASSERT_EQUAL_INT(CDS_OK, result.status);
    TEST_ASSERT_EQUAL_PTR(state.bytes, result.ptr);
    TEST_ASSERT_TRUE(state.size == 3);
    TEST_ASSERT_EQUAL_UINT(3, state.calls);
}

static void test_heap_simultaneous_calloc_and_reuse(void)
{
    const cds_allocator_t *heap = cds_allocator_default();
    TEST_ASSERT_NOT_NULL(heap);
    TEST_ASSERT_EQUAL_PTR(heap, cds_allocator_default());
    TEST_ASSERT_NULL(heap->context);
    TEST_ASSERT_NOT_NULL(heap->alloc);
    TEST_ASSERT_NOT_NULL(heap->realloc);
    TEST_ASSERT_NOT_NULL(heap->free);

    for (unsigned cycle = 0; cycle < 32; cycle++) {
        cds_alloc_result_t first = cds_allocator_calloc(heap, 5, 13);
        TEST_ASSERT_EQUAL_INT(CDS_OK, first.status);
        TEST_ASSERT_NOT_NULL(first.ptr);
        cds_alloc_result_t second = cds_allocator_calloc(heap, 7, 11);
        TEST_ASSERT_EQUAL_INT(CDS_OK, second.status);
        TEST_ASSERT_NOT_NULL(second.ptr);
        memset(first.ptr, 0xa5, 65);
        TEST_ASSERT_EACH_EQUAL_UINT8(0, second.ptr, 77);
        memset(second.ptr, 0x5a, 77);
        TEST_ASSERT_EACH_EQUAL_UINT8(0xa5, first.ptr, 65);
        TEST_ASSERT_EQUAL_INT(CDS_OK, cds_allocator_free(heap, second.ptr));
        TEST_ASSERT_EQUAL_INT(CDS_OK, cds_allocator_free(heap, first.ptr));
    }
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_allocator_free(heap, NULL));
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

        memset((cds_byte_t *)result.ptr + 8, 24, 8);
        TEST_ASSERT_EACH_EQUAL_UINT8(24, (cds_byte_t *)result.ptr + 8, 8);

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
    RUN_TEST(test_every_missing_callback_rejects_all_wrappers);
    RUN_TEST(test_invalid_alignment_and_resize_sizes_never_dispatch);
    RUN_TEST(test_calloc_boundary_and_callback_failure);
    RUN_TEST(test_default_wrappers_forward_alignment_on_success);
    RUN_TEST(test_heap_simultaneous_calloc_and_reuse);
    RUN_TEST(test_heap_resize_preserves_prefix);
    return UNITY_END();
}
