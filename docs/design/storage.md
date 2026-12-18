# Storage Design

> **Related documents:** [Core Design](../core.md) · [Memory Design](memory.md) · [Style Guide](../STYLE_GUIDE.md)

## 1. Purpose and scope

The storage module provides contiguous memory for containers and algorithms.
Choose the interface according to who owns the bytes and how the length is measured.

| Interface | Ownership | Length | Empty storage |
| --- | --- | --- | --- |
| [Buffer](../../include/buffer.h) | Owns its data | Resizable byte count | Size must be positive |
| [Array](../../include/array.h) | Owns its data | Fixed element count | Zero elements are valid with a positive element size |
| [Span](../../include/span.h) | Borrows its data | Element count | Zero elements permit a NULL data pointer |

## 2. Allocation and lifetime

Buffers and arrays borrow their allocator. Passing NULL selects the default heap
allocator. Keep a custom allocator and its context alive until destruction succeeds.
Destroy arena-backed owners before resetting or destroying their arena.

A successful buffer resize preserves the handle and the common prefix of the
data. Growth clears the additional bytes. Obtain fresh pointers and spans after
a size change. On failure the original buffer remains usable, so keep its handle
until the resize succeeds.

An array allocates storage only for its fixed element count. An empty array
still owns its metadata. Cloning creates independent storage using the allocator
passed to cds_array_clone(). If elements contain pointers, the clone holds copies
of those pointers and shares their targets.

Both destroy functions accept NULL. If a release fails, retain the handle and
retry destruction once the allocator can release the remaining allocations.
Some storage may already be gone. Stop using any borrowed pointers and spans
before the first destruction attempt.

## 3. Working with views

A span can refer to an array, a buffer or caller-owned memory. The caller must
provide enough accessible bytes and suitable alignment for typed access.
Constructors preserve the supplied fields. Access and memory operations check
the range and byte count but cannot verify the extent of the backing allocation.

The following example updates the middle two elements through a slice. The
original array sees both writes. Only the array needs destruction.

```c
#include "array.h"

int main(void)
{
    cds_array_return_t result = cds_array_create(4, sizeof(int), NULL);
    if (result.status != CDS_OK) {
        return 1;
    }

    cds_span_t all = cds_array_as_span(result.array);
    cds_span_t middle = cds_span_subspan(all, 1, 2);
    int value = 7;
    cds_status_t status = cds_span_fill(middle, &value);
    int ok = status == CDS_OK && middle.count == 2 &&
             *(const int *)cds_array_const_at(result.array, 1) == value &&
             *(const int *)cds_array_const_at(result.array, 2) == value;

    return cds_array_destroy(result.array) == CDS_OK && ok ? 0 : 1;
}
```

A slice at the end with count zero is valid and retains the element width.
An invalid range returns a zero-initialised span. Neither case permits element
access.

## 4. Copying and comparison

Array copies require identical counts and element sizes. A span copy writes
the source into the destination prefix and leaves any remaining elements alone.
Overlapping views are supported. A nonempty source requires a matching element
width and enough destination elements.

Equality checks the count, element size and byte representation. Padding bytes
can affect comparisons of structures. Initialise storage before reading or
comparing its contents. Clearing bytes does not guarantee a valid value for
every C type.
