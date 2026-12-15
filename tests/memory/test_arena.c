#include "cds/arena.h"
#include "unity.h"

#include <string.h>

void setUp(void) {}
void tearDown(void) {}

static void assert_stats(
    const cds_arena_t *arena, cds_size_t capacity, cds_size_t used,
    cds_size_t remaining, cds_size_t blocks
)
{
    TEST_ASSERT_TRUE(capacity == cds_arena_capacity(arena));
    TEST_ASSERT_TRUE(used == cds_arena_used(arena));
    TEST_ASSERT_TRUE(remaining == cds_arena_remaining(arena));
    TEST_ASSERT_TRUE(blocks == cds_arena_block_count(arena));
}

static void test_configuration(void)
{
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_arena_create(NULL).status);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT,
                          cds_arena_create(&(cds_arena_config_t){0}).status);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT,
                          cds_arena_create(&(cds_arena_config_t){
                              .capacity = 8, .max_capacity = 7
                          }).status);
    TEST_ASSERT_NULL(cds_arena_get_allocator(NULL));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_arena_reset(NULL));
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_INVALID_ARGUMENT, cds_arena_destroy(NULL));
    assert_stats(NULL, 0, 0, 0, 0);

    cds_arena_result_t created = cds_arena_create(&(cds_arena_config_t){
        .capacity = 1, .max_capacity = 1, .growth_increment = 256
    });
    TEST_ASSERT_EQUAL_INT(CDS_OK, created.status);
    assert_stats(created.ptr, 1, 0, 1, 1);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_arena_destroy(created.ptr));
}

static void test_fixed_alignment_and_exhaustion(void)
{
    cds_size_t alignment = _Alignof(max_align_t);
    cds_arena_result_t created = cds_arena_create(&(cds_arena_config_t){
        .capacity = 2 * alignment
    });
    TEST_ASSERT_EQUAL_INT(CDS_OK, created.status);
    const cds_allocator_t *allocator = cds_arena_get_allocator(created.ptr);

    cds_alloc_result_t first = cds_allocator_alloc_aligned(allocator, 1, 1);
    TEST_ASSERT_EQUAL_INT(CDS_OK, first.status);
    *(cds_byte_t *)first.ptr = 17;

    cds_alloc_result_t failure = cds_allocator_alloc(allocator, alignment + 1);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, failure.status);
    TEST_ASSERT_NULL(failure.ptr);
    assert_stats(created.ptr, 2 * alignment, 1, 2 * alignment - 1, 1);

    cds_alloc_result_t last = cds_allocator_calloc(allocator, alignment, 1);
    TEST_ASSERT_EQUAL_INT(CDS_OK, last.status);
    TEST_ASSERT_EQUAL_PTR((cds_byte_t *)first.ptr + alignment, last.ptr);
    TEST_ASSERT_EACH_EQUAL_UINT8(0, last.ptr, alignment);
    assert_stats(created.ptr, 2 * alignment, 2 * alignment, 0, 1);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY,
                          cds_allocator_alloc(allocator, 1).status);
    TEST_ASSERT_EQUAL_UINT8(17, *(cds_byte_t *)first.ptr);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_arena_destroy(created.ptr));
}

static void test_growth_uses_current_block_and_reset(void)
{
    cds_arena_config_t config = {
        .capacity = 8, .auto_grow = true, .max_capacity = 21
    };
    cds_arena_result_t created = cds_arena_create(&config);
    TEST_ASSERT_EQUAL_INT(CDS_OK, created.status);
    cds_arena_t *arena = created.ptr;
    const cds_allocator_t *allocator = cds_arena_get_allocator(arena);
    config.auto_grow = false;

    cds_alloc_result_t initial = cds_allocator_alloc_aligned(allocator, 2, 1);
    TEST_ASSERT_EQUAL_INT(CDS_OK, initial.status);
    memset(initial.ptr, 42, 2);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_allocator_alloc_aligned(allocator, 7, 1).status);
    assert_stats(arena, 16, 9, 1, 2);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_allocator_alloc_aligned(allocator, 4, 1).status);
    assert_stats(arena, 21, 13, 1, 3);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY,
                          cds_allocator_alloc_aligned(allocator, 2, 1).status);
    assert_stats(arena, 21, 13, 1, 3);
    TEST_ASSERT_EACH_EQUAL_UINT8(42, initial.ptr, 2);

    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_arena_reset(arena));
    TEST_ASSERT_EQUAL_PTR(allocator, cds_arena_get_allocator(arena));
    assert_stats(arena, 8, 0, 8, 1);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_allocator_alloc(allocator, 10).status);
    assert_stats(arena, 18, 10, 0, 2);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_arena_reset(arena));
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_arena_reset(arena));
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_arena_destroy(arena));
}

static void test_resize_and_logical_free(void)
{
    cds_arena_result_t created = cds_arena_create(&(cds_arena_config_t){
        .capacity = 16, .auto_grow = true, .max_capacity = 40
    });
    TEST_ASSERT_EQUAL_INT(CDS_OK, created.status);
    cds_arena_t *arena = created.ptr;
    const cds_allocator_t *allocator = cds_arena_get_allocator(arena);

    cds_alloc_result_t first = cds_allocator_alloc_aligned(allocator, 4, 1);
    TEST_ASSERT_EQUAL_INT(CDS_OK, first.status);
    memset(first.ptr, 42, 4);
    cds_alloc_result_t last = cds_allocator_alloc_aligned(allocator, 4, 1);
    TEST_ASSERT_EQUAL_INT(CDS_OK, last.status);
    memset(last.ptr, 21, 4);

    cds_alloc_result_t resized = cds_allocator_realloc_aligned(allocator, last.ptr, 4, 8, 1);
    TEST_ASSERT_EQUAL_INT(CDS_OK, resized.status);
    TEST_ASSERT_EQUAL_PTR(last.ptr, resized.ptr);
    TEST_ASSERT_EACH_EQUAL_UINT8(21, resized.ptr, 4);
    assert_stats(arena, 16, 12, 4, 1);
    resized = cds_allocator_realloc_aligned(allocator, resized.ptr, 8, 2, 1);
    TEST_ASSERT_EQUAL_INT(CDS_OK, resized.status);
    assert_stats(arena, 16, 6, 10, 1);

    cds_alloc_result_t earlier = cds_allocator_realloc_aligned(allocator, first.ptr, 4, 2, 1);
    TEST_ASSERT_EQUAL_INT(CDS_OK, earlier.status);
    TEST_ASSERT_EQUAL_PTR(first.ptr, earlier.ptr);
    assert_stats(arena, 16, 6, 10, 1);
    earlier = cds_allocator_realloc_aligned(allocator, earlier.ptr, 2, 12, 1);
    TEST_ASSERT_EQUAL_INT(CDS_OK, earlier.status);
    TEST_ASSERT_EACH_EQUAL_UINT8(42, earlier.ptr, 2);
    TEST_ASSERT_EACH_EQUAL_UINT8(21, resized.ptr, 2);
    assert_stats(arena, 32, 18, 4, 2);

    cds_alloc_result_t failed = cds_allocator_realloc_aligned(allocator, earlier.ptr, 12, 25, 1);
    TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, failed.status);
    TEST_ASSERT_NULL(failed.ptr);
    TEST_ASSERT_EACH_EQUAL_UINT8(42, earlier.ptr, 2);
    assert_stats(arena, 32, 18, 4, 2);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_allocator_free(allocator, earlier.ptr));
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_allocator_free(allocator, resized.ptr));
    assert_stats(arena, 32, 18, 4, 2);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_allocator_alloc_aligned(allocator, 4, 1).status);
    assert_stats(arena, 32, 22, 0, 2);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_arena_destroy(arena));
}

static void test_growth_resize_preserves_alignment_and_arena_isolation(void)
{
    size_t alignment = _Alignof(max_align_t);
    const cds_arena_config_t config = {.capacity = alignment, .auto_grow = true};
    cds_arena_result_t first = cds_arena_create(&config);
    TEST_ASSERT_EQUAL_INT(CDS_OK, first.status);
    cds_arena_result_t second = cds_arena_create(&config);
    TEST_ASSERT_EQUAL_INT(CDS_OK, second.status);

    const cds_allocator_t *source = cds_arena_get_allocator(first.ptr);
    const cds_allocator_t *other = cds_arena_get_allocator(second.ptr);
    TEST_ASSERT_EQUAL_PTR(first.ptr, source->context);
    TEST_ASSERT_EQUAL_PTR(second.ptr, other->context);
    cds_alloc_result_t original = cds_allocator_alloc(source, alignment);
    TEST_ASSERT_EQUAL_INT(CDS_OK, original.status);
    cds_alloc_result_t independent = cds_allocator_alloc(other, alignment);
    TEST_ASSERT_EQUAL_INT(CDS_OK, independent.status);
    memset(original.ptr, 0x5a, alignment);
    memset(independent.ptr, 0xa5, alignment);

    cds_alloc_result_t moved = cds_allocator_realloc_aligned(
        source, original.ptr, alignment, alignment + 1, alignment
    );
    TEST_ASSERT_EQUAL_INT(CDS_OK, moved.status);
    TEST_ASSERT_NOT_NULL(moved.ptr);
    TEST_ASSERT_TRUE((uintptr_t)moved.ptr % alignment == 0);
    TEST_ASSERT_EACH_EQUAL_UINT8(0x5a, moved.ptr, alignment);
    assert_stats(first.ptr, 2 * alignment + 1, 2 * alignment + 1, 0, 2);
    assert_stats(second.ptr, alignment, alignment, 0, 1);

    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_arena_destroy(first.ptr));
    TEST_ASSERT_EACH_EQUAL_UINT8(0xa5, independent.ptr, alignment);
    TEST_ASSERT_EQUAL_INT(CDS_OK, cds_arena_destroy(second.ptr));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_configuration);
    RUN_TEST(test_fixed_alignment_and_exhaustion);
    RUN_TEST(test_growth_uses_current_block_and_reset);
    RUN_TEST(test_resize_and_logical_free);
    RUN_TEST(test_growth_resize_preserves_alignment_and_arena_isolation);
    return UNITY_END();
}
