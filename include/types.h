#ifndef CDS_TYPES_H
#define CDS_TYPES_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

/* Unsigned integers */
/** @brief Unsigned integer of exactly 8 bits. */
typedef uint8_t  cds_u8_t;
/** @brief Unsigned integer of exactly 16 bits. */
typedef uint16_t cds_u16_t;
/** @brief Unsigned integer of exactly 32 bits. */
typedef uint32_t cds_u32_t;
/** @brief Unsigned integer of exactly 64 bits. */
typedef uint64_t cds_u64_t;

/* Signed integers */
/** @brief Signed integer of exactly 8 bits. */
typedef int8_t  cds_i8_t;
/** @brief Signed integer of exactly 16 bits. */
typedef int16_t cds_i16_t;
/** @brief Signed integer of exactly 32 bits. */
typedef int32_t cds_i32_t;
/** @brief Signed integer of exactly 64 bits. */
typedef int64_t cds_i64_t;

/* Common types */
/** @brief Unsigned type for object sizes and counts. */
typedef size_t        cds_size_t;
/** @brief Signed type for differences between pointers into the same array. */
typedef ptrdiff_t     cds_ptrdiff_t;
/** @brief Boolean value. */
typedef bool          cds_bool_t;
/** @brief Unsigned character type for accessing object representations. */
typedef unsigned char cds_byte_t;

#endif
