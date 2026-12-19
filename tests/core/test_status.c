#include "unity.h"
#include "status.h"

void setUp(void) {
}

void tearDown(void) {
}

static void test_status_ok_is_zero(void) {
    TEST_ASSERT_EQUAL_INT(0, CDS_OK);
}

static void test_status_string_ok(void) {
    TEST_ASSERT_EQUAL_STRING(
        "Success",
        cds_status_string(CDS_OK)
    );
}

static void test_status_string_invalid_argument(void) {
    TEST_ASSERT_EQUAL_STRING(
        "Invalid argument",
        cds_status_string(CDS_ERROR_INVALID_ARGUMENT)
    );
}

static void test_status_string_out_of_memory(void) {
    TEST_ASSERT_EQUAL_STRING(
        "Out of memory",
        cds_status_string(CDS_ERROR_OUT_OF_MEMORY)
    );
}

static void test_status_string_out_of_bounds(void) {
    TEST_ASSERT_EQUAL_STRING(
        "Out of bounds",
        cds_status_string(CDS_ERROR_OUT_OF_BOUNDS)
    );
}

static void test_status_string_overflow(void) {
    TEST_ASSERT_EQUAL_STRING(
        "Arithmetic overflow",
        cds_status_string(CDS_ERROR_OVERFLOW)
    );
}

static void test_status_string_unknown(void) {
    TEST_ASSERT_EQUAL_STRING(
        "Unknown status",
        cds_status_string((cds_status_t)999)
    );
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_status_ok_is_zero);
    RUN_TEST(test_status_string_ok);
    RUN_TEST(test_status_string_invalid_argument);
    RUN_TEST(test_status_string_out_of_memory);
    RUN_TEST(test_status_string_out_of_bounds);
    RUN_TEST(test_status_string_overflow);
    RUN_TEST(test_status_string_unknown);

    return UNITY_END();
}
