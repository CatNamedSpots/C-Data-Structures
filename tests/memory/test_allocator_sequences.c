#include "cds/arena.h"
#include "unity.h"

#include <string.h>

enum { SLOT_COUNT = 32, STEP_COUNT = 4096 };

typedef struct {
    cds_byte_t *ptr;
    size_t size;
    size_t alignment;
    cds_byte_t pattern;
} allocation_t;

void setUp(void) {}
void tearDown(void) {}

static uint32_t next_random(uint32_t *state)
{
    *state = (uint32_t)(*state * UINT32_C(1664525) + UINT32_C(1013904223));
    return *state >> 8;
}

static size_t choose_alignment(uint32_t random)
{
    size_t alignment = 1;
    while ((random & 1) != 0 && alignment < _Alignof(max_align_t)) {
        alignment *= 2;
        random >>= 1;
    }
    return alignment;
}

static void check_live_allocations(const allocation_t slots[SLOT_COUNT])
{
    for (size_t i = 0; i < SLOT_COUNT; i++) {
        const allocation_t *slot = &slots[i];
        if (slot->ptr != NULL) {
            TEST_ASSERT_TRUE((uintptr_t)slot->ptr % slot->alignment == 0);
            TEST_ASSERT_EACH_EQUAL_UINT8(slot->pattern, slot->ptr, slot->size);
        }
    }
}

static void run_sequence(const cds_allocator_t *allocator, cds_arena_t *arena)
{
    allocation_t slots[SLOT_COUNT] = {0};
    uint32_t random = UINT32_C(0x5c698f42);
    unsigned successes = 0;
    unsigned failures = 0;
    unsigned resizes = 0;

    for (unsigned step = 0; step < STEP_COUNT; step++) {
        allocation_t *slot = &slots[next_random(&random) % SLOT_COUNT];
        size_t size = 1 + next_random(&random) % 80;
        size_t capacity = cds_arena_capacity(arena);
        size_t used = cds_arena_used(arena);
        size_t remaining = cds_arena_remaining(arena);
        size_t blocks = cds_arena_block_count(arena);
        cds_alloc_result_t result;

        if (slot->ptr == NULL) {
            slot->alignment = choose_alignment(next_random(&random));
            result = cds_allocator_calloc_aligned(allocator, size, 1, slot->alignment);
            if (result.status == CDS_OK) {
                TEST_ASSERT_NOT_NULL(result.ptr);
                TEST_ASSERT_EACH_EQUAL_UINT8(0, result.ptr, size);
            }
        } else if (next_random(&random) % 4 == 0) {
            TEST_ASSERT_EQUAL_INT(CDS_OK, cds_allocator_free(allocator, slot->ptr));
            *slot = (allocation_t){0};
            TEST_ASSERT_TRUE(used == cds_arena_used(arena));
            TEST_ASSERT_TRUE(capacity == cds_arena_capacity(arena));
            TEST_ASSERT_TRUE(remaining == cds_arena_remaining(arena));
            TEST_ASSERT_TRUE(blocks == cds_arena_block_count(arena));
            continue;
        } else {
            result = cds_allocator_realloc_aligned(
                allocator, slot->ptr, slot->size, size, slot->alignment
            );
            if (result.status == CDS_OK) {
                TEST_ASSERT_NOT_NULL(result.ptr);
                size_t prefix = size < slot->size ? size : slot->size;
                TEST_ASSERT_EACH_EQUAL_UINT8(slot->pattern, result.ptr, prefix);
                resizes++;
            }
        }

        if (result.status == CDS_OK) {
            slot->ptr = result.ptr;
            slot->size = size;
            slot->pattern = (cds_byte_t)(1 + (slot - slots));
            memset(slot->ptr, slot->pattern, size);
            successes++;
        } else {
            TEST_ASSERT_NOT_NULL(arena);
            TEST_ASSERT_EQUAL_INT(CDS_ERROR_OUT_OF_MEMORY, result.status);
            TEST_ASSERT_NULL(result.ptr);
            TEST_ASSERT_TRUE(used == cds_arena_used(arena));
            TEST_ASSERT_TRUE(capacity == cds_arena_capacity(arena));
            TEST_ASSERT_TRUE(remaining == cds_arena_remaining(arena));
            TEST_ASSERT_TRUE(blocks == cds_arena_block_count(arena));
            failures++;
        }
        check_live_allocations(slots);

        if (arena != NULL && step % 127 == 126) {
            TEST_ASSERT_EQUAL_INT(CDS_OK, cds_arena_reset(arena));
            memset(slots, 0, sizeof(slots));
            TEST_ASSERT_TRUE(cds_arena_remaining(arena) == cds_arena_capacity(arena));
            TEST_ASSERT_TRUE(cds_arena_used(arena) == 0);
            TEST_ASSERT_TRUE(cds_arena_block_count(arena) == 1);
        }
    }

    for (size_t i = 0; i < SLOT_COUNT; i++) {
        TEST_ASSERT_EQUAL_INT(CDS_OK, cds_allocator_free(allocator, slots[i].ptr));
    }
    TEST_ASSERT_TRUE(successes > 100);
    TEST_ASSERT_TRUE(resizes > 10);
    if (arena != NULL) {
        TEST_ASSERT_TRUE(failures > 100);
    }
}

static void test_heap_mixed_operations(void)
{
    run_sequence(cds_allocator_default(), NULL);
}

static void test_fixed_and_growing_arena_mixed_operations(void)
{
    const cds_arena_config_t configs[] = {
        {.capacity = 384},
        {.capacity = 384, .auto_grow = true, .growth_increment = 73, .max_capacity = 801}
    };

    for (size_t i = 0; i < sizeof(configs) / sizeof(configs[0]); i++) {
        cds_arena_result_t created = cds_arena_create(&configs[i]);
        TEST_ASSERT_EQUAL_INT(CDS_OK, created.status);
        run_sequence(cds_arena_get_allocator(created.ptr), created.ptr);
        TEST_ASSERT_EQUAL_INT(CDS_OK, cds_arena_destroy(created.ptr));
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_heap_mixed_operations);
    RUN_TEST(test_fixed_and_growing_arena_mixed_operations);
    return UNITY_END();
}
