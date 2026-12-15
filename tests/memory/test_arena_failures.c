#include "cds/arena.h"
#include "unity.h"

static cds_size_t calls;
static cds_size_t fail_on_call;
static cds_size_t live_allocations;

void setUp(void)
{
    calls = 0;
    fail_on_call = 0;
    live_allocations = 0;
}

void tearDown(void)
{
    TEST_ASSERT_EQUAL_UINT(0, live_allocations);
}

static cds_alloc_result_t backing_alloc(void *context, cds_size_t size, cds_size_t alignment)
{
    (void)context;
    if (++calls == fail_on_call) {
        return (cds_alloc_result_t){CDS_ERROR_OUT_OF_MEMORY, NULL};
    }

    cds_alloc_result_t result = cds_allocator_alloc_aligned(
        cds_allocator_default(), size, alignment
    );
    if (result.status == CDS_OK) {
        live_allocations++;
    }
    return result;
}

static cds_alloc_result_t backing_realloc(
    void *context, void *ptr, cds_size_t old_size,
    cds_size_t new_size, cds_size_t alignment
)
{
    (void)context;
    (void)ptr;
    (void)old_size;
    (void)new_size;
    (void)alignment;
    TEST_FAIL_MESSAGE("Arena backing allocations must never be resized");
    return (cds_alloc_result_t){CDS_ERROR_INVALID_ARGUMENT, NULL};
}

static cds_status_t backing_free(void *context, void *ptr)
{
    (void)context;
    live_allocations--;
    return cds_allocator_free(cds_allocator_default(), ptr);
}

const cds_allocator_t *cds_test_arena_backing_allocator(void)
{
    static const cds_allocator_t backing = {
        NULL, backing_alloc, backing_realloc, backing_free
    };
    return &backing;
}

static void test_creation_failures_release_partial_allocations(void)
{
    for (cds_size_t stage = 1; stage <= 3; stage++) {
        calls = 0;
        fail_on_call = stage;
        cds_arena_result_t result = cds_arena_create(&(cds_arena_config_t){.capacity = 8});
        TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, result.status);
        TEST_ASSERT_NULL(result.ptr);
        TEST_ASSERT_EQUAL_UINT(stage, calls);
        TEST_ASSERT_EQUAL_UINT(0, live_allocations);
    }
}

static void test_growth_failures_preserve_state(void)
{
    cds_arena_result_t created = cds_arena_create(&(cds_arena_config_t){
        .capacity = 8, .auto_grow = true
    });
    TEST_ASSERT_EQUAL_INT(CDS_OK, created.status);
    const cds_allocator_t *allocator = cds_arena_get_allocator(created.ptr);
    cds_alloc_result_t original = cds_allocator_alloc_aligned(allocator, 8, 1);
    TEST_ASSERT_EQUAL_INT(CDS_OK, original.status);
    *(cds_byte_t *)original.ptr = 42;

    cds_size_t before = calls;
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OVERFLOW,
                          cds_allocator_alloc_aligned(allocator, SIZE_MAX, 1).status);
    TEST_ASSERT_EQUAL_UINT(before, calls);

    for (cds_size_t stage = 1; stage <= 2; stage++) {
        fail_on_call = calls + stage;
        cds_alloc_result_t result = cds_allocator_realloc_aligned(
            allocator, original.ptr, 8, 9, 1
        );
        TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, result.status);
        TEST_ASSERT_NULL(result.ptr);
        TEST_ASSERT_EQUAL_UINT(8, cds_arena_capacity(created.ptr));
        TEST_ASSERT_EQUAL_UINT(8, cds_arena_used(created.ptr));
        TEST_ASSERT_EQUAL_UINT(0, cds_arena_remaining(created.ptr));
        TEST_ASSERT_EQUAL_UINT(1, cds_arena_block_count(created.ptr));
        TEST_ASSERT_EQUAL_UINT8(42, *(cds_byte_t *)original.ptr);
        TEST_ASSERT_EQUAL_UINT(3, live_allocations);
    }

    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_allocator_alloc(allocator, 1).status);
    TEST_ASSERT_EQUAL_UINT(5, live_allocations);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_arena_reset(created.ptr));
    TEST_ASSERT_EQUAL_UINT(3, live_allocations);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_arena_destroy(created.ptr));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_creation_failures_release_partial_allocations);
    RUN_TEST(test_growth_failures_preserve_state);
    return UNITY_END();
}
