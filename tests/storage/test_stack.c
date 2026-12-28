#include "stack.h"
#include "unity.h"

#include <stddef.h>
#include <stdint.h>

#define OK(expr) TEST_ASSERT_EQUAL_INT(CDS_OK, (expr))
#define INVALID(expr) TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, (expr))
#define BOUNDS(expr) TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_BOUNDS, (expr))

static unsigned requests, releases, fail_request, fail_release, live;

static void check_alignment(cds_alloc_result_t result, size_t alignment) {
    if (result.status == CDS_OK) {
        TEST_ASSERT_EQUAL_UINT(_Alignof(max_align_t), alignment);
        TEST_ASSERT_TRUE((uintptr_t)result.ptr % alignment == 0);
    }
}

static cds_alloc_result_t allocate(void* context, size_t size, size_t alignment) {
    (void)context;
    if (++requests == fail_request) {
        return (cds_alloc_result_t){.status = CDS_ERROR_OUT_OF_MEMORY};
    }
    cds_alloc_result_t result = cds_allocator_alloc_aligned(cds_allocator_default(), size, alignment);
    if (result.status == CDS_OK) {
        check_alignment(result, alignment);
        ++live;
    }
    return result;
}

static cds_alloc_result_t resize(void* context, void* ptr, size_t old_size,
                                 size_t new_size, size_t alignment) {
    (void)context;
    if (++requests == fail_request) {
        return (cds_alloc_result_t){.status = CDS_ERROR_OUT_OF_MEMORY};
    }
    cds_alloc_result_t result = cds_allocator_realloc_aligned(
        cds_allocator_default(), ptr, old_size, new_size, alignment);
    check_alignment(result, alignment);
    return result;
}

static cds_status_t release(void* context, void* ptr) {
    (void)context;
    if (++releases == fail_release) {
        return CDS_ERROR_INVALID_ARGUMENT;
    }
    cds_status_t status = cds_allocator_free(cds_allocator_default(), ptr);
    if (status == CDS_OK) {
        --live;
    }
    return status;
}

static const cds_allocator_t tracked = {.alloc = allocate, .realloc = resize, .free = release};

void setUp(void) {
    requests = releases = fail_request = fail_release = live = 0;
}

void tearDown(void) {
    TEST_ASSERT_EQUAL_UINT(0, live);
}

static cds_stack_t* create_stack(size_t width, const cds_allocator_t* allocator) {
    cds_stack_return_t result = cds_stack_create(width, allocator);
    OK(result.status);
    TEST_ASSERT_NOT_NULL(result.stack);
    TEST_ASSERT_TRUE(cds_stack_is_empty(result.stack));
    TEST_ASSERT_EQUAL_UINT(width, cds_stack_element_size(result.stack));
    return result.stack;
}

static void test_reverse_order_across_growth(void) {
    cds_stack_t* stack = create_stack(sizeof(int), NULL);
    enum { total = 100000 };
    for (int i = 0; i < total; ++i) {
        OK(cds_stack_push(stack, &i));
        TEST_ASSERT_EQUAL_UINT(i + 1, cds_stack_count(stack));
        int top = -1;
        OK(cds_stack_peek(stack, &top));
        TEST_ASSERT_EQUAL_INT(i, top);
        TEST_ASSERT_EQUAL_UINT(i + 1, cds_stack_count(stack));
    }
    for (int i = total - 1; i >= 0; --i) {
        int out = -1;
        OK(cds_stack_peek(stack, &out));
        TEST_ASSERT_EQUAL_INT(i, out);
        TEST_ASSERT_EQUAL_UINT(i + 1, cds_stack_count(stack));
        out = -1;
        OK(cds_stack_pop(stack, &out));
        TEST_ASSERT_EQUAL_INT(i, out);
        TEST_ASSERT_EQUAL_UINT(i, cds_stack_count(stack));
    }
    TEST_ASSERT_TRUE(cds_stack_is_empty(stack));
    OK(cds_stack_destroy(stack));
}

static void test_interleaved_byte_copies(void) {
    unsigned char a[] = {1, 0, 3}, b[] = {4, 5, 6}, out[3];
    cds_stack_t* stack = create_stack(sizeof a, &tracked);
    OK(cds_stack_push(stack, a));
    OK(cds_stack_push(stack, b));
    OK(cds_stack_pop(stack, out));
    TEST_ASSERT_EQUAL_MEMORY(b, out, sizeof b);
    OK(cds_stack_push(stack, out));
    out[0] = 0;
    OK(cds_stack_pop(stack, out));
    TEST_ASSERT_EQUAL_MEMORY(b, out, sizeof b);
    OK(cds_stack_pop(stack, out));
    TEST_ASSERT_EQUAL_MEMORY(a, out, sizeof a);
    OK(cds_stack_destroy(stack));
}

static void test_invalid_arguments(void) {
    cds_stack_return_t result = cds_stack_create(0, NULL);
    INVALID(result.status);
    TEST_ASSERT_NULL(result.stack);
    cds_allocator_t invalid = {0};
    result = cds_stack_create(sizeof(int), &invalid);
    INVALID(result.status);
    TEST_ASSERT_NULL(result.stack);
    int value = 42;
    INVALID(cds_stack_push(NULL, &value));
    INVALID(cds_stack_peek(NULL, &value));
    INVALID(cds_stack_pop(NULL, &value));
    TEST_ASSERT_TRUE(cds_stack_is_empty(NULL));
    TEST_ASSERT_EQUAL_UINT(0, cds_stack_count(NULL));
    TEST_ASSERT_EQUAL_UINT(0, cds_stack_element_size(NULL));
    cds_stack_clear(NULL);
    OK(cds_stack_destroy(NULL));

    cds_stack_t* stack = create_stack(sizeof value, NULL);
    INVALID(cds_stack_push(stack, NULL));
    OK(cds_stack_push(stack, &value));
    INVALID(cds_stack_pop(stack, NULL));
    INVALID(cds_stack_peek(stack, NULL));
    TEST_ASSERT_EQUAL_UINT(1, cds_stack_count(stack));
    int out = 0;
    OK(cds_stack_pop(stack, &out));
    TEST_ASSERT_EQUAL_INT(42, out);
    OK(cds_stack_destroy(stack));
}

static void test_underflow_and_clear_reuse(void) {
    cds_stack_t* stack = create_stack(sizeof(int), &tracked);
    int value = 7;
    BOUNDS(cds_stack_pop(stack, &value));
    OK(cds_stack_push(stack, &value));
    TEST_ASSERT_FALSE(cds_stack_is_empty(stack));
    unsigned before = requests;
    cds_stack_clear(stack);
    TEST_ASSERT_EQUAL_UINT(0, cds_stack_count(stack));
    BOUNDS(cds_stack_peek(stack, &value));
    BOUNDS(cds_stack_pop(stack, &value));
    TEST_ASSERT_EQUAL_INT(7, value);
    OK(cds_stack_push(stack, &value));
    TEST_ASSERT_EQUAL_UINT(before, requests);
    OK(cds_stack_destroy(stack));
}

static void test_creation_failure(void) {
    fail_request = 1;
    cds_stack_return_t result = cds_stack_create(sizeof(int), &tracked);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, result.status);
    TEST_ASSERT_NULL(result.stack);
}

static void test_push_failures_preserve_order(void) {
    for (unsigned failure = 2; failure <= 4; ++failure) {
        requests = 0;
        fail_request = failure;
        cds_stack_t* stack = create_stack(sizeof(int), &tracked);
        for (int i = 0; i < 2; ++i) {
            if (i == (failure == 4 ? 1 : 0)) {
                TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, cds_stack_push(stack, &i));
                TEST_ASSERT_EQUAL_UINT(i, cds_stack_count(stack));
            }
            OK(cds_stack_push(stack, &i));
        }
        int out;
        OK(cds_stack_pop(stack, &out));
        TEST_ASSERT_EQUAL_INT(1, out);
        OK(cds_stack_pop(stack, &out));
        TEST_ASSERT_EQUAL_INT(0, out);
        OK(cds_stack_destroy(stack));
    }
}

static void test_retry_destroy(void) {
    for (unsigned failure = 1; failure <= 3; ++failure) {
        releases = 0;
        fail_release = failure;
        cds_stack_t* stack = create_stack(sizeof(int), &tracked);
        OK(cds_stack_push(stack, &(int){9}));
        INVALID(cds_stack_destroy(stack));
        OK(cds_stack_destroy(stack));
    }
}

static void test_destroy_empty_and_populated(void) {
    OK(cds_stack_destroy(create_stack(sizeof(int), NULL)));
    OK(cds_stack_destroy(create_stack(sizeof(int), &tracked)));
    TEST_ASSERT_EQUAL_UINT(0, live);
    cds_stack_t* stack = create_stack(sizeof(int), &tracked);
    for (int i = 0; i < 100; ++i) {
        OK(cds_stack_push(stack, &i));
    }
    TEST_ASSERT_TRUE(live > 0);
    OK(cds_stack_destroy(stack));
}

static void test_char_reuse_after_drain(void) {
    cds_stack_t* stack = create_stack(sizeof(char), NULL);
    for (int i = 0; i < 10000; ++i) {
        char value = (char)('a' + i % 26);
        char out = 0;
        OK(cds_stack_push(stack, &value));
        OK(cds_stack_pop(stack, &out));
        TEST_ASSERT_EQUAL_CHAR(value, out);
        TEST_ASSERT_TRUE(cds_stack_is_empty(stack));
    }
    OK(cds_stack_destroy(stack));
}

static void test_aligned_struct_copies(void) {
    typedef struct {
        _Alignas(max_align_t) int id;
        char label[5];
    } record_t;
    cds_stack_t* stack = create_stack(sizeof(record_t), &tracked);
    record_t input = {0, "data"};
    for (int i = 0; i < 129; ++i) {
        input.id = i;
        OK(cds_stack_push(stack, &input));
    }
    input.label[0] = 'X';
    for (int i = 128; i >= 0; --i) {
        record_t out;
        OK(cds_stack_pop(stack, &out));
        TEST_ASSERT_EQUAL_INT(i, out.id);
        TEST_ASSERT_EQUAL_MEMORY("data", out.label, sizeof out.label);
    }
    OK(cds_stack_destroy(stack));
}

static void test_fill_clear_cycles(void) {
    cds_stack_t* stack = create_stack(sizeof(int), &tracked);
    unsigned warmed = 0;
    for (int cycle = 0; cycle < 200; ++cycle) {
        for (int i = 0; i < 512; ++i) {
            int value = cycle + i;
            OK(cds_stack_push(stack, &value));
        }
        if (!cycle) {
            warmed = requests;
        }
        TEST_ASSERT_EQUAL_UINT(warmed, requests);
        int top;
        OK(cds_stack_peek(stack, &top));
        TEST_ASSERT_EQUAL_INT(cycle + 511, top);
        cds_stack_clear(stack);
        TEST_ASSERT_EQUAL_UINT(0, cds_stack_count(stack));
        BOUNDS(cds_stack_peek(stack, &top));
    }
    OK(cds_stack_destroy(stack));
}

static void test_failed_mutations_preserve_full_stack(void) {
    cds_stack_t* stack = create_stack(sizeof(int), &tracked);
    for (int i = 0; i < 64; ++i) {
        OK(cds_stack_push(stack, &i));
    }
    fail_request = requests + 1;
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, cds_stack_push(stack, &(int){99}));
    TEST_ASSERT_EQUAL_UINT(64, cds_stack_count(stack));
    INVALID(cds_stack_pop(stack, NULL));
    TEST_ASSERT_EQUAL_UINT(64, cds_stack_count(stack));
    for (int i = 63; i >= 0; --i) {
        int out;
        OK(cds_stack_pop(stack, &out));
        TEST_ASSERT_EQUAL_INT(i, out);
    }
    OK(cds_stack_destroy(stack));
}

static void test_seeded_reference_sequence(void) {
    int reference[1024];
    size_t count = 0;
    uint32_t seed = 0xC0FFEEu;
    cds_stack_t* stack = create_stack(sizeof(int), &tracked);
    for (unsigned step = 0; step < 100000; ++step) {
        seed = seed * 1664525u + 1013904223u;
        unsigned action = seed >> 24;
        int out = -1;
        if (action == 0) {
            cds_stack_clear(stack);
            count = 0;
        } else if (action < 135 && count < 1024) {
            int value = (int)(seed & 0x7fff);
            OK(cds_stack_push(stack, &value));
            reference[count++] = value;
        } else if (action < 230) {
            if (count) {
                OK(cds_stack_pop(stack, &out));
                --count;
                TEST_ASSERT_EQUAL_INT(reference[count], out);
            } else {
                BOUNDS(cds_stack_pop(stack, &out));
                TEST_ASSERT_EQUAL_INT(-1, out);
            }
        }
        out = -1;
        if (count) {
            OK(cds_stack_peek(stack, &out));
            TEST_ASSERT_EQUAL_INT(reference[count - 1], out);
        } else {
            BOUNDS(cds_stack_peek(stack, &out));
            TEST_ASSERT_EQUAL_INT(-1, out);
        }
        TEST_ASSERT_EQUAL_UINT(count, cds_stack_count(stack));
        TEST_ASSERT_EQUAL_INT(count == 0, cds_stack_is_empty(stack));
    }
    OK(cds_stack_destroy(stack));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_destroy_empty_and_populated);
    RUN_TEST(test_char_reuse_after_drain);
    RUN_TEST(test_aligned_struct_copies);
    RUN_TEST(test_fill_clear_cycles);
    RUN_TEST(test_failed_mutations_preserve_full_stack);
    RUN_TEST(test_seeded_reference_sequence);
    RUN_TEST(test_reverse_order_across_growth);
    RUN_TEST(test_interleaved_byte_copies);
    RUN_TEST(test_invalid_arguments);
    RUN_TEST(test_underflow_and_clear_reuse);
    RUN_TEST(test_creation_failure);
    RUN_TEST(test_push_failures_preserve_order);
    RUN_TEST(test_retry_destroy);
    return UNITY_END();
}
