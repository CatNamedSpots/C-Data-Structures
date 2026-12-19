#include "arena.h"
#include "vector.h"
#include "unity.h"

#include <string.h>

#define ASSERT_OK(expr) TEST_ASSERT_EQUAL_INT(CDS_OK, (expr))
#define ASSERT_INVALID(expr) TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, (expr))
#define ASSERT_BOUNDS(expr) TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_BOUNDS, (expr))
#define ASSERT_OOM(expr) TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, (expr))

static unsigned requests, releases, fail_request, fail_release, live, moves;

static cds_alloc_result_t allocate(void* context, size_t size, size_t alignment)
{
    (void)context;
    if (++requests == fail_request) {
        return (cds_alloc_result_t){.status = CDS_ERROR_OUT_OF_MEMORY, .ptr = NULL};
    }
    cds_alloc_result_t result = cds_allocator_alloc_aligned(cds_allocator_default(), size, alignment);
    if (result.status == CDS_OK) {
        ++live;
    }
    return result;
}

static cds_status_t release(void* context, void* ptr)
{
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

/* Allocate before freeing so stale element pointers cannot work by accident. */
static cds_alloc_result_t relocate(void* context, void* ptr, size_t old_size,
                                   size_t new_size, size_t alignment)
{
    cds_alloc_result_t result = allocate(context, new_size, alignment);
    if (result.status == CDS_OK) {
        memcpy(result.ptr, ptr, old_size < new_size ? old_size : new_size);
        ASSERT_OK(cds_allocator_free(cds_allocator_default(), ptr));
        --live;
        ++moves;
    }
    return result;
}

static const cds_allocator_t tracked = {
    .alloc = allocate,
    .realloc = relocate,
    .free = release
};

void setUp(void)
{
    requests = releases = fail_request = fail_release = live = moves = 0;
}

void tearDown(void)
{
    TEST_ASSERT_EQUAL_UINT(0, live);
}

static cds_vector_t* create(size_t width, const cds_allocator_t* allocator)
{
    cds_vector_return_t result = cds_vector_create(width, allocator);
    ASSERT_OK(result.status);
    TEST_ASSERT_NOT_NULL(result.vector);
    return result.vector;
}

static void check_ints(cds_vector_t* vector, const int* expected, size_t count)
{
    cds_span_t span = cds_vector_as_span(vector);
    cds_span_const_t view = cds_vector_as_const_span(vector);
    TEST_ASSERT_EQUAL(count, cds_vector_count(vector));
    TEST_ASSERT_EQUAL(count, span.count);
    TEST_ASSERT_EQUAL(count, view.count);
    TEST_ASSERT_EQUAL(sizeof(int), span.element_size);
    TEST_ASSERT_EQUAL(sizeof(int), view.element_size);
    TEST_ASSERT_EQUAL(sizeof(int), cds_vector_element_size(vector));
    TEST_ASSERT_EQUAL(count * sizeof(int), cds_vector_size_bytes(vector));
    TEST_ASSERT_TRUE(cds_vector_capacity(vector) >= count);
    TEST_ASSERT_EQUAL(count == 0, cds_vector_is_empty(vector));
    TEST_ASSERT_EQUAL_PTR(span.data, view.data);
    TEST_ASSERT_NULL(cds_vector_at(vector, count));
    TEST_ASSERT_NULL(cds_vector_const_at(vector, count));
    if (count) {
        TEST_ASSERT_EQUAL_INT_ARRAY(expected, view.data, count);
        TEST_ASSERT_EQUAL_PTR(span.data, cds_vector_at(vector, 0));
        TEST_ASSERT_EQUAL_PTR((int*)span.data + count - 1, cds_vector_const_at(vector, count - 1));
    }
}

static void test_null_queries(void)
{
    TEST_ASSERT_TRUE(cds_vector_is_empty(NULL));
    TEST_ASSERT_EQUAL(0, cds_vector_count(NULL));
    TEST_ASSERT_EQUAL(0, cds_vector_capacity(NULL));
    TEST_ASSERT_EQUAL(0, cds_vector_element_size(NULL));
    TEST_ASSERT_EQUAL(0, cds_vector_size_bytes(NULL));
    TEST_ASSERT_NULL(cds_vector_as_span(NULL).data);
    TEST_ASSERT_NULL(cds_vector_as_const_span(NULL).data);
    TEST_ASSERT_NULL(cds_vector_at(NULL, 0));
    TEST_ASSERT_NULL(cds_vector_const_at(NULL, 0));
}

static void test_null_mutations(void)
{
    int value = 1;
    ASSERT_INVALID(cds_vector_set(NULL, 0, &value));
    ASSERT_INVALID(cds_vector_insert(NULL, 0, &value));
    ASSERT_INVALID(cds_vector_push_back(NULL, &value));
    ASSERT_INVALID(cds_vector_pop_back(NULL));
    ASSERT_INVALID(cds_vector_remove(NULL, 0));
    ASSERT_INVALID(cds_vector_reserve(NULL, 0));
    ASSERT_INVALID(cds_vector_resize(NULL, 0));
    cds_vector_clear(NULL);
    ASSERT_OK(cds_vector_destroy(NULL));
}

static void test_zero_width(void)
{
    cds_vector_return_t result = cds_vector_create(0, &tracked);
    ASSERT_INVALID(result.status);
    TEST_ASSERT_NULL(result.vector);
    TEST_ASSERT_EQUAL_UINT(0, requests);
}

static void test_empty_vector(void)
{
    cds_vector_t* vector = create(sizeof(int), &tracked);
    ASSERT_OK(cds_vector_reserve(vector, 0));
    ASSERT_OK(cds_vector_resize(vector, 0));
    ASSERT_BOUNDS(cds_vector_pop_back(vector));
    ASSERT_BOUNDS(cds_vector_remove(vector, 0));
    ASSERT_BOUNDS(cds_vector_insert(vector, 1, &(int){7}));
    TEST_ASSERT_EQUAL(0, cds_vector_capacity(vector));
    TEST_ASSERT_EQUAL_UINT(1, requests);
    check_ints(vector, NULL, 0);
    ASSERT_OK(cds_vector_destroy(vector));
}

static void test_null_values(void)
{
    cds_vector_t* vector = create(sizeof(int), NULL);
    int value = 42;
    ASSERT_OK(cds_vector_push_back(vector, &value));
    ASSERT_INVALID(cds_vector_set(vector, 0, NULL));
    ASSERT_INVALID(cds_vector_insert(vector, 0, NULL));
    ASSERT_INVALID(cds_vector_push_back(vector, NULL));
    check_ints(vector, &value, 1);
    ASSERT_OK(cds_vector_destroy(vector));
}

static void test_invalid_indices(void)
{
    cds_vector_t* vector = create(sizeof(int), NULL);
    int value = 17;
    ASSERT_OK(cds_vector_reserve(vector, 32));
    ASSERT_OK(cds_vector_push_back(vector, &value));
    size_t indices[] = {1, 2, 31, 32, SIZE_MAX};
    for (size_t i = 0; i < sizeof(indices) / sizeof(indices[0]); ++i) {
        size_t index = indices[i];
        TEST_ASSERT_NULL(cds_vector_at(vector, index));
        TEST_ASSERT_NULL(cds_vector_const_at(vector, index));
        ASSERT_BOUNDS(cds_vector_set(vector, index, &value));
        ASSERT_BOUNDS(cds_vector_remove(vector, index));
        if (index > 1) {
            ASSERT_BOUNDS(cds_vector_insert(vector, index, &value));
        }
        check_ints(vector, &value, 1);
    }
    ASSERT_OK(cds_vector_destroy(vector));
}

static void test_reserved_addresses_stay_stable(void)
{
    cds_vector_t* vector = create(sizeof(int), &tracked);
    ASSERT_OK(cds_vector_reserve(vector, 64));
    ASSERT_OK(cds_vector_push_back(vector, &(int){0}));
    int* first = cds_vector_at(vector, 0);
    unsigned before = requests;
    for (int i = 1; i < 64; ++i) {
        ASSERT_OK(cds_vector_push_back(vector, &i));
        ASSERT_OK(cds_vector_reserve(vector, i));
        TEST_ASSERT_EQUAL_PTR(first, cds_vector_at(vector, 0));
    }
    TEST_ASSERT_EQUAL_UINT(before, requests);
    ASSERT_OK(cds_vector_destroy(vector));
}

static void test_views_and_set_share_storage(void)
{
    cds_vector_t* vector = create(sizeof(int), NULL);
    ASSERT_OK(cds_vector_resize(vector, 3));
    cds_span_t span = cds_vector_as_span(vector);
    *(int*)cds_span_at(span, 1) = 43;
    ASSERT_OK(cds_vector_set(vector, 0, cds_vector_at(vector, 1)));
    ASSERT_OK(cds_vector_set(vector, 0, cds_vector_at(vector, 0)));
    *(int*)cds_vector_at(vector, 2) = -1;
    check_ints(vector, (int[]){43, 43, -1}, 3);
    ASSERT_OK(cds_vector_destroy(vector));
}

static void test_resize_clears_reused_bytes(void)
{
    cds_vector_t* vector = create(sizeof(int), &tracked);
    ASSERT_OK(cds_vector_resize(vector, 4));
    check_ints(vector, (int[]){0, 0, 0, 0}, 4);
    ASSERT_OK(cds_span_fill(cds_vector_as_span(vector), &(int){9}));
    ASSERT_OK(cds_vector_resize(vector, 1));
    ASSERT_OK(cds_vector_resize(vector, 3));
    check_ints(vector, (int[]){9, 0, 0}, 3);
    ASSERT_OK(cds_vector_resize(vector, 6));
    check_ints(vector, (int[]){9, 0, 0, 0, 0, 0}, 6);
    size_t capacity = cds_vector_capacity(vector);
    cds_vector_clear(vector);
    check_ints(vector, NULL, 0);
    TEST_ASSERT_EQUAL(capacity, cds_vector_capacity(vector));
    ASSERT_OK(cds_vector_resize(vector, 1));
    check_ints(vector, (int[]){0}, 1);
    ASSERT_OK(cds_vector_resize(vector, 0));
    TEST_ASSERT_EQUAL(capacity, cds_vector_capacity(vector));
    ASSERT_OK(cds_vector_destroy(vector));
}

static void test_insert_every_internal_source_and_position(void)
{
    for (size_t spare = 0; spare <= 1; ++spare) {
        for (size_t source = 0; source < 5; ++source) {
            for (size_t index = 0; index <= 5; ++index) {
                cds_vector_t* vector = create(sizeof(int), &tracked);
                ASSERT_OK(cds_vector_reserve(vector, 5 + spare));
                for (int i = 0; i < 5; ++i) {
                    ASSERT_OK(cds_vector_push_back(vector, &i));
                }
                unsigned before = moves;
                const int* value = cds_vector_const_at(vector, source);
                ASSERT_OK(cds_vector_insert(vector, index, value));
                TEST_ASSERT_EQUAL_UINT(before + (spare == 0), moves);
                int expected[6];
                for (size_t i = 0; i < 6; ++i) {
                    expected[i] = (int)(i == index ? source : i - (i > index));
                }
                check_ints(vector, expected, 6);
                ASSERT_OK(cds_vector_remove(vector, index));
                check_ints(vector, (int[]){0, 1, 2, 3, 4}, 5);
                ASSERT_OK(cds_vector_destroy(vector));
            }
        }
    }
}

static void test_odd_width_elements(void)
{
    cds_vector_t* vector = create(3, &tracked);
    unsigned char bytes[] = {0, 255, 3, 4, 0, 6};
    ASSERT_OK(cds_vector_push_back(vector, bytes));
    ASSERT_OK(cds_vector_push_back(vector, bytes + 3));
    ASSERT_OK(cds_vector_insert(vector, 0, cds_vector_at(vector, 1)));
    TEST_ASSERT_EQUAL(9, cds_vector_size_bytes(vector));
    TEST_ASSERT_EQUAL_MEMORY(bytes + 3, cds_vector_at(vector, 0), 3);
    TEST_ASSERT_EQUAL_MEMORY(bytes, cds_vector_at(vector, 1), 6);
    ASSERT_OK(cds_vector_remove(vector, 1));
    TEST_ASSERT_EQUAL_MEMORY(bytes + 3, cds_vector_at(vector, 1), 3);
    ASSERT_OK(cds_vector_destroy(vector));
}

static void test_large_aligned_elements(void)
{
    typedef struct {
        max_align_t alignment;
        unsigned char payload[4097];
    } record_t;
    record_t record;
    memset(&record, 0xA5, sizeof(record));
    cds_vector_t* vector = create(sizeof(record), NULL);
    for (size_t i = 0; i < 65; ++i) {
        ASSERT_OK(cds_vector_push_back(vector, &record));
    }
    for (size_t i = 0; i < 65; ++i) {
        const void* ptr = cds_vector_const_at(vector, i);
        TEST_ASSERT_TRUE((uintptr_t)ptr % _Alignof(record_t) == 0);
        TEST_ASSERT_EQUAL_MEMORY(&record, ptr, sizeof(record));
    }
    ASSERT_OK(cds_vector_destroy(vector));
}

static void test_overflow_preserves_storage(void)
{
    cds_vector_t* vector = create(sizeof(int), &tracked);
    int value = 55;
    ASSERT_OK(cds_vector_push_back(vector, &value));
    unsigned before = requests;
    size_t excessive = SIZE_MAX / sizeof(int) + 1;
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OVERFLOW, cds_vector_reserve(vector, excessive));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OVERFLOW, cds_vector_resize(vector, SIZE_MAX));
    TEST_ASSERT_EQUAL_UINT(before, requests);
    check_ints(vector, &value, 1);
    ASSERT_OK(cds_vector_destroy(vector));
}

static void test_metadata_allocation_failure(void)
{
    fail_request = 1;
    cds_vector_return_t result = cds_vector_create(sizeof(int), &tracked);
    ASSERT_OOM(result.status);
    TEST_ASSERT_NULL(result.vector);
}

static void test_first_push_allocation_failures(void)
{
    for (unsigned offset = 1; offset <= 2; ++offset) {
        cds_vector_t* vector = create(sizeof(int), &tracked);
        fail_request = requests + offset;
        int value = 8;
        ASSERT_OOM(cds_vector_push_back(vector, &value));
        TEST_ASSERT_EQUAL_UINT(1, live);
        TEST_ASSERT_EQUAL(0, cds_vector_capacity(vector));
        check_ints(vector, NULL, 0);
        ASSERT_OK(cds_vector_push_back(vector, &value));
        check_ints(vector, &value, 1);
        ASSERT_OK(cds_vector_destroy(vector));
    }
}

static void test_failed_growth_is_atomic(void)
{
    cds_vector_t* vector = create(sizeof(int), &tracked);
    int values[] = {12, 25};
    ASSERT_OK(cds_vector_resize(vector, 2));
    memcpy(cds_vector_at(vector, 0), values, sizeof(values));
    int* source = cds_vector_at(vector, 1);
    fail_request = requests + 1;
    ASSERT_OOM(cds_vector_insert(vector, 0, source));
    check_ints(vector, values, 2);
    fail_request = requests + 1;
    ASSERT_OOM(cds_vector_push_back(vector, source));
    fail_request = requests + 1;
    ASSERT_OOM(cds_vector_resize(vector, 9));
    fail_request = requests + 1;
    ASSERT_OOM(cds_vector_reserve(vector, 10));
    TEST_ASSERT_EQUAL_PTR(source, cds_vector_at(vector, 1));
    TEST_ASSERT_EQUAL(2, cds_vector_capacity(vector));
    check_ints(vector, values, 2);
    ASSERT_OK(cds_vector_push_back(vector, source));
    check_ints(vector, (int[]){12, 25, 25}, 3);
    ASSERT_OK(cds_vector_destroy(vector));
}

static void test_destroy_retry_at_each_release(void)
{
    for (unsigned offset = 1; offset <= 3; ++offset) {
        cds_vector_t* vector = create(sizeof(int), &tracked);
        ASSERT_OK(cds_vector_resize(vector, 8));
        fail_release = releases + offset;
        ASSERT_INVALID(cds_vector_destroy(vector));
        TEST_ASSERT_EQUAL_UINT(4 - offset, live);
        ASSERT_OK(cds_vector_destroy(vector));
        TEST_ASSERT_EQUAL_UINT(0, live);
    }
}

static void test_arena_exhaustion(void)
{
    cds_arena_config_t config = {.capacity = 1024};
    cds_arena_result_t arena = cds_arena_create(&config);
    ASSERT_OK(arena.status);
    cds_vector_t* vector = create(sizeof(int), cds_arena_get_allocator(arena.ptr));
    int value = 123;
    ASSERT_OK(cds_vector_push_back(vector, &value));
    ASSERT_OOM(cds_vector_resize(vector, 4096));
    check_ints(vector, &value, 1);
    ASSERT_OK(cds_vector_destroy(vector));
    ASSERT_OK(cds_arena_destroy(arena.ptr));
}

/* Compare every transition against a fixed array, with reproducible inputs. */
static void run_sequence(const cds_allocator_t* allocator, uint32_t state)
{
    enum { LIMIT = 128 };
    int expected[LIMIT] = {0};
    size_t count = 0;
    cds_vector_t* vector = create(sizeof(int), allocator);
    for (unsigned step = 0; step < 25000; ++step) {
        state = state * 1664525u + 1013904223u;
        unsigned operation = state >> 28;
        int value = (int)(state & 0x7FFF);
        size_t index = (state >> 8) % (count + 1);
        if (operation < 5 && count < LIMIT) {
            ASSERT_OK(cds_vector_insert(vector, index, &value));
            for (size_t i = count; i > index; --i) {
                expected[i] = expected[i - 1];
            }
            expected[index] = value;
            ++count;
        } else if (operation < 8 && index < count) {
            ASSERT_OK(cds_vector_remove(vector, index));
            --count;
            for (size_t i = index; i < count; ++i) {
                expected[i] = expected[i + 1];
            }
        } else if (operation == 8 && count) {
            ASSERT_OK(cds_vector_pop_back(vector));
            --count;
        } else if (operation == 9) {
            size_t target = state % (LIMIT + 1);
            ASSERT_OK(cds_vector_resize(vector, target));
            for (size_t i = count; i < target; ++i) {
                expected[i] = 0;
            }
            count = target;
        } else if (operation == 10) {
            cds_vector_clear(vector);
            count = 0;
        } else if (operation == 11) {
            ASSERT_OK(cds_vector_reserve(vector, state % (LIMIT + 1)));
        } else if (operation == 12 && index < count && count < LIMIT) {
            ASSERT_OK(cds_vector_push_back(vector, cds_vector_at(vector, index)));
            expected[count++] = expected[index];
        } else if (index < count) {
            ASSERT_OK(cds_vector_set(vector, index, &value));
            expected[index] = value;
        } else {
            ASSERT_BOUNDS(cds_vector_remove(vector, count));
        }
        check_ints(vector, expected, count);
    }
    ASSERT_OK(cds_vector_destroy(vector));
}

static void test_heap_sequence(void)
{
    run_sequence(NULL, 0x12345678u);
}

static void test_relocating_sequence(void)
{
    run_sequence(&tracked, 0xABCDEF01u);
}

/* Test copy used to predict observed capacity changes. */
/* For a full vector with nonzero element size, zero means no room to grow. */
static inline cds_size_t vector_next_capacity(cds_size_t count, cds_size_t element_size)
{
    cds_size_t limit = SIZE_MAX / element_size;
    if (count >= limit) {
        return 0;
    }
    if (count == 0) {
        return 1;
    }
    return count > limit / 2 ? limit : count * 2;
}

static void test_sustained_growth_and_drain(void)
{
    cds_vector_t* vector = create(sizeof(int), &tracked);
    size_t expected_capacity = 0;
    for (int i = 0; i < 65537; ++i) {
        if ((size_t)i == expected_capacity) {
            expected_capacity = vector_next_capacity(expected_capacity, sizeof(int));
        }
        ASSERT_OK(cds_vector_push_back(vector, &i));
        TEST_ASSERT_TRUE(cds_vector_capacity(vector) == expected_capacity);
    }
    TEST_ASSERT_TRUE(moves > 0);
    size_t capacity = cds_vector_capacity(vector);
    for (int i = 65536; i >= 0; --i) {
        const int* last = cds_vector_const_at(vector, i);
        TEST_ASSERT_NOT_NULL(last);
        TEST_ASSERT_EQUAL_INT(i, *last);
        ASSERT_OK(cds_vector_pop_back(vector));
        TEST_ASSERT_NULL(cds_vector_at(vector, i));
    }
    TEST_ASSERT_EQUAL(capacity, cds_vector_capacity(vector));
    ASSERT_BOUNDS(cds_vector_pop_back(vector));
    ASSERT_OK(cds_vector_destroy(vector));
}

static void test_pointer_elements_are_shallow_copies(void)
{
    cds_vector_t* vector = create(sizeof(int*), NULL);
    int number = 7;
    int* pointer = &number;
    ASSERT_OK(cds_vector_push_back(vector, &pointer));
    pointer = NULL;
    ASSERT_OK(cds_vector_push_back(vector, &pointer));
    TEST_ASSERT_NULL(*(int**)cds_vector_at(vector, 1));
    int* borrowed = *(int**)cds_vector_at(vector, 0);
    TEST_ASSERT_EQUAL_PTR(&number, borrowed);
    ASSERT_OK(cds_vector_destroy(vector));
    TEST_ASSERT_EQUAL_INT(7, *borrowed);
}

static void test_empty_destroy_retry(void)
{
    cds_vector_t* vector = create(sizeof(int), &tracked);
    fail_release = 1;
    ASSERT_INVALID(cds_vector_destroy(vector));
    TEST_ASSERT_EQUAL_UINT(1, live);
    ASSERT_OK(cds_vector_destroy(vector));
}

static void test_initial_reservation_without_elements(void)
{
    cds_vector_t* vector = create(sizeof(int), &tracked);
    ASSERT_OK(cds_vector_reserve(vector, 37));
    size_t capacity = cds_vector_capacity(vector);
    TEST_ASSERT_TRUE(capacity >= 37);
    check_ints(vector, NULL, 0);
    unsigned before = requests;
    ASSERT_OK(cds_vector_reserve(vector, capacity));
    TEST_ASSERT_EQUAL_UINT(before, requests);
    ASSERT_OK(cds_vector_destroy(vector));
    TEST_ASSERT_EQUAL_UINT(requests, releases);
}

static void test_characters_including_embedded_null(void)
{
    const char text[] = "ab\0cd";
    cds_vector_t* vector = create(sizeof(char), &tracked);
    for (size_t i = 0; i < sizeof(text); ++i) {
        ASSERT_OK(cds_vector_push_back(vector, &text[i]));
    }
    TEST_ASSERT_EQUAL(sizeof(text), cds_vector_size_bytes(vector));
    TEST_ASSERT_EQUAL_MEMORY(text, cds_vector_at(vector, 0), sizeof(text));
    ASSERT_OK(cds_vector_remove(vector, 2));
    TEST_ASSERT_EQUAL_STRING("abcd", cds_vector_const_at(vector, 0));
    ASSERT_OK(cds_vector_destroy(vector));
}

static void test_refresh_borrows_after_mutations(void)
{
    cds_vector_t* vector = create(sizeof(int), &tracked);
    ASSERT_OK(cds_vector_reserve(vector, 4));
    ASSERT_OK(cds_vector_push_back(vector, &(int){11}));
    int* first = cds_vector_at(vector, 0);
    cds_span_t span = cds_vector_as_span(vector);
    cds_span_const_t view = cds_vector_as_const_span(vector);
    ASSERT_OK(cds_vector_reserve(vector, 4));
    ASSERT_OK(cds_vector_set(vector, 0, &(int){22}));
    TEST_ASSERT_EQUAL_PTR(first, span.data);
    TEST_ASSERT_EQUAL_PTR(first, view.data);
    TEST_ASSERT_EQUAL_INT(22, *(const int*)cds_span_const_at(view, 0));
    TEST_ASSERT_NULL(cds_span_at(span, 1));
    TEST_ASSERT_NULL(cds_span_const_at(view, 1));

    ASSERT_OK(cds_vector_push_back(vector, &(int){33}));
    TEST_ASSERT_EQUAL_PTR(first, cds_vector_at(vector, 0));
    ASSERT_OK(cds_vector_insert(vector, 0, &(int){44}));
    check_ints(vector, (int[]){44, 22, 33}, 3);
    ASSERT_OK(cds_vector_remove(vector, 0));
    check_ints(vector, (int[]){22, 33}, 2);

    /* Observe relocation via the allocator. Never compare a freed pointer. */
    ASSERT_OK(cds_vector_reserve(vector, cds_vector_capacity(vector) + 1));
    TEST_ASSERT_EQUAL_UINT(1, moves);
    check_ints(vector, (int[]){22, 33}, 2);
    ASSERT_OK(cds_vector_destroy(vector));
}

static void test_growth_at_count_limit(void)
{
    TEST_ASSERT_TRUE(vector_next_capacity(SIZE_MAX, 1) == 0);
    TEST_ASSERT_TRUE(vector_next_capacity(SIZE_MAX - 1, 1) == SIZE_MAX);
    TEST_ASSERT_TRUE(vector_next_capacity(SIZE_MAX / 2, 1) == SIZE_MAX - 1);
    TEST_ASSERT_TRUE(vector_next_capacity(SIZE_MAX / 2 + 1, 1) == SIZE_MAX);
}

static void test_growth_at_byte_limit(void)
{
    size_t limit = SIZE_MAX / 3;
    TEST_ASSERT_TRUE(vector_next_capacity(limit / 2, 3) == 2 * (limit / 2));
    TEST_ASSERT_TRUE(vector_next_capacity(limit / 2 + 1, 3) == limit);
    TEST_ASSERT_TRUE(vector_next_capacity(limit, 3) == 0);
    TEST_ASSERT_TRUE(vector_next_capacity(0, SIZE_MAX) == 1);
    TEST_ASSERT_TRUE(vector_next_capacity(1, SIZE_MAX) == 0);

    cds_vector_t* vector = create(SIZE_MAX, &tracked);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OVERFLOW, cds_vector_resize(vector, 2));
    TEST_ASSERT_EQUAL_UINT(1, requests);
    TEST_ASSERT_TRUE(cds_vector_is_empty(vector));
    ASSERT_OK(cds_vector_destroy(vector));
}

static void test_repeated_single_element_lifecycles(void)
{
    for (int i = 0; i < 1000; ++i) {
        cds_vector_t* vector = create(sizeof(int), &tracked);
        ASSERT_OK(cds_vector_insert(vector, 0, &i));
        check_ints(vector, &i, 1);
        ASSERT_OK(cds_vector_remove(vector, 0));
        check_ints(vector, NULL, 0);
        ASSERT_BOUNDS(cds_vector_remove(vector, 0));
        ASSERT_OK(cds_vector_push_back(vector, &i));
        ASSERT_OK(cds_vector_pop_back(vector));
        check_ints(vector, NULL, 0);
        ASSERT_OK(cds_vector_destroy(vector));
        TEST_ASSERT_EQUAL_UINT(0, live);
    }
}

static void test_shared_allocator_independent_vectors(void)
{
    cds_vector_t* left = create(sizeof(int), &tracked);
    cds_vector_t* right = create(sizeof(int), &tracked);
    ASSERT_OK(cds_vector_push_back(right, &(int){97}));
    int* stable = cds_vector_at(right, 0);
    for (int i = 0; i < 257; ++i) {
        ASSERT_OK(cds_vector_push_back(left, &i));
    }
    ASSERT_OK(cds_vector_destroy(left));
    TEST_ASSERT_EQUAL_PTR(stable, cds_vector_at(right, 0));
    ASSERT_OK(cds_vector_push_back(right, stable));
    check_ints(right, (int[]){97, 97}, 2);
    ASSERT_OK(cds_vector_destroy(right));
}

static void test_large_records_with_borrowed_pointers(void)
{
    typedef struct {
        int* external;
        unsigned char payload[4096];
    } record_t;
    int number = 9;
    record_t record = {.external = &number, .payload = {1}};
    cds_vector_t* vector = create(sizeof(record), &tracked);
    ASSERT_OK(cds_vector_push_back(vector, &record));
    ASSERT_OK(cds_vector_push_back(vector, cds_vector_at(vector, 0)));
    record.payload[0] = 5;
    number = 42;
    for (size_t i = 0; i < 2; ++i) {
        const record_t* copy = cds_vector_const_at(vector, i);
        TEST_ASSERT_EQUAL_PTR(&number, copy->external);
        TEST_ASSERT_EQUAL_INT(42, *copy->external);
        TEST_ASSERT_EQUAL_UINT8(1, copy->payload[0]);
    }
    ASSERT_OK(cds_vector_destroy(vector));
    TEST_ASSERT_EQUAL_INT(42, number);
}

static void test_failure_at_every_allocation_in_append_sequence(void)
{
    /* Stop when the injected failure lies beyond the final request. */
    for (unsigned failure = 1; ; ++failure) {
        requests = 0;
        fail_request = failure;
        cds_vector_return_t result = cds_vector_create(sizeof(int), &tracked);
        if (failure == 1) {
            ASSERT_OOM(result.status);
            TEST_ASSERT_NULL(result.vector);
            TEST_ASSERT_EQUAL_UINT(0, live);
            continue;
        }
        ASSERT_OK(result.status);
        cds_vector_t* vector = result.vector;
        int expected[513];
        bool failed = false;
        for (size_t i = 0; i < 513; ++i) {
            expected[i] = (int)i;
            size_t capacity = cds_vector_capacity(vector);
            cds_status_t status = cds_vector_push_back(vector, &expected[i]);
            if (status != CDS_OK) {
                ASSERT_OOM(status);
                TEST_ASSERT_EQUAL_UINT(failure, requests);
                TEST_ASSERT_EQUAL(capacity, cds_vector_capacity(vector));
                check_ints(vector, expected, i);
                ASSERT_OK(cds_vector_push_back(vector, &expected[i]));
                failed = true;
            }
        }
        check_ints(vector, expected, 513);
        ASSERT_OK(cds_vector_destroy(vector));
        TEST_ASSERT_EQUAL_UINT(0, live);
        if (!failed) {
            TEST_ASSERT_TRUE(failure > requests);
            break;
        }
    }
}

static void test_first_reserve_rollback_failure(void)
{
    cds_vector_t* vector = create(sizeof(int), &tracked);
    /* Fail the payload allocation and the release of the buffer metadata. */
    fail_request = requests + 2;
    fail_release = releases + 1;
    ASSERT_OOM(cds_vector_reserve(vector, 5));
    check_ints(vector, NULL, 0);
    ASSERT_OK(cds_vector_destroy(vector));
    TEST_ASSERT_EQUAL_UINT(0, live);
}

static void test_growth_failure_then_cleanup_failure(void)
{
    cds_vector_t* vector = create(sizeof(int), &tracked);
    ASSERT_OK(cds_vector_push_back(vector, &(int){18}));
    fail_request = requests + 1;
    fail_release = releases + 1;
    ASSERT_OOM(cds_vector_reserve(vector, 100));
    check_ints(vector, (int[]){18}, 1);
    ASSERT_INVALID(cds_vector_destroy(vector));
    ASSERT_OK(cds_vector_destroy(vector));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_first_reserve_rollback_failure);
    RUN_TEST(test_initial_reservation_without_elements);
    RUN_TEST(test_characters_including_embedded_null);
    RUN_TEST(test_refresh_borrows_after_mutations);
    RUN_TEST(test_growth_at_count_limit);
    RUN_TEST(test_growth_at_byte_limit);
    RUN_TEST(test_repeated_single_element_lifecycles);
    RUN_TEST(test_shared_allocator_independent_vectors);
    RUN_TEST(test_large_records_with_borrowed_pointers);
    RUN_TEST(test_failure_at_every_allocation_in_append_sequence);
    RUN_TEST(test_growth_failure_then_cleanup_failure);
    RUN_TEST(test_sustained_growth_and_drain);
    RUN_TEST(test_pointer_elements_are_shallow_copies);
    RUN_TEST(test_empty_destroy_retry);
    RUN_TEST(test_null_queries);
    RUN_TEST(test_null_mutations);
    RUN_TEST(test_zero_width);
    RUN_TEST(test_empty_vector);
    RUN_TEST(test_null_values);
    RUN_TEST(test_invalid_indices);
    RUN_TEST(test_reserved_addresses_stay_stable);
    RUN_TEST(test_views_and_set_share_storage);
    RUN_TEST(test_resize_clears_reused_bytes);
    RUN_TEST(test_insert_every_internal_source_and_position);
    RUN_TEST(test_odd_width_elements);
    RUN_TEST(test_large_aligned_elements);
    RUN_TEST(test_overflow_preserves_storage);
    RUN_TEST(test_metadata_allocation_failure);
    RUN_TEST(test_first_push_allocation_failures);
    RUN_TEST(test_failed_growth_is_atomic);
    RUN_TEST(test_destroy_retry_at_each_release);
    RUN_TEST(test_arena_exhaustion);
    RUN_TEST(test_heap_sequence);
    RUN_TEST(test_relocating_sequence);
    return UNITY_END();
}
