#ifndef CDS_STATUS_H
#define CDS_STATUS_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

/* Unsigned integers */
typedef uint8_t  cds_u8_t;
typedef uint16_t cds_u16_t;
typedef uint32_t cds_u32_t;
typedef uint64_t cds_u64_t;

/* Signed integers */
typedef int8_t  cds_i8_t;
typedef int16_t cds_i16_t;
typedef int32_t cds_i32_t;
typedef int64_t cds_i64_t;

/* Common types */
typedef size_t        cds_size_t;
typedef ptrdiff_t     cds_ptrdiff_t;
typedef bool          cds_bool_t;
typedef unsigned char cds_byte_t;

#endif
