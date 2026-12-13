# Project Style Guide

C-Data-Structures (CDS) is a collaborative C library built by university students. It aims to provide reusable data structures, algorithms and memory utilities for practical applications.

## Naming

| Item | Convention | Example |
| --- | --- | --- |
| Public functions | `cds_<module>_<operation>` | `cds_arena_reset()` |
| Public types | `cds_<name>_t` | `cds_allocator_t` |
| Callbacks | `cds_<name>_fn` | `cds_compare_fn` |
| Variables and members | `snake_case` | `element_size` |
| Constants and macros | `CDS_UPPER_SNAKE_CASE` | `CDS_ERR_ALLOC` |
| Private functions | `snake_case`, `static` where possible | `grow_buffer()` |
| Files | `snake_case` | `arena.c` |

Use module prefixes as namespaces, for example `cds_arena_*`, `cds_allocator_*` and `cds_vector_*`.

## Formatting

- Use C17, four-space indentation and no tabs.
- Use braces for control statements, even single-line bodies.
- Prefer descriptive names and simple, readable code.
- Comment why something is done, rather than restating the code.

## Example

```c
cds_status_t cds_arena_reset(cds_arena_t *arena)
{
    if (arena == NULL) {
        return CDS_ERR_INVALID_ARG;
    }

    arena->offset = 0;
    return CDS_OK;
}
```

## Contribution rules

- Put public headers in `include/cds/` and implementations in `src/`.
- Use the CDS allocator interface for library-owned dynamic memory.
- Check allocation failures and document memory ownership.
- Add tests for new functionality and fix compiler warnings.
- Keep changes focused on the relevant GitHub issue.
