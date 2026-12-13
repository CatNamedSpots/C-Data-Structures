# Core Design

The core provides the shared foundations for C-Data-Structures. Start with the features below and extend them as the library grows. This document is a guide, not a final API specification.

## Memory allocation

All owning data structures should allocate memory through a common allocator interface rather than directly calling `malloc()` or `free()`.

The interface should support:

- Allocation, reallocation and deallocation.
- A context pointer for allocator-specific state.
- Memory alignment and allocation failure handling.
- A default allocator and optional custom allocators per container.

### Heap allocator

The default allocator wraps the standard C functions `malloc()`, `realloc()` and `free()` (with appropriate alignment handling). It provides general-purpose allocation without requiring users to configure anything.

### Arena allocator

An optional allocator that reserves a contiguous memory region upfront and serves allocations by advancing an offset.

- Track capacity, used memory and the current offset.
- Respect alignment and reject requests that exceed capacity.
- Reset the arena to reclaim memory in bulk.
- Individual frees do not reclaim space; resetting or destroying the arena invalidates its allocations.
- Define resizing behaviour before implementation.

```mermaid
flowchart TD
    A[Data structures] --> B[CDS allocator interface]
    B --> C[Default heap allocator]
    B --> D[Optional arena allocator]
    C --> E[malloc / realloc / free]
    D --> F[Preallocated memory region]
```

Future additions could include pool allocators, allocation tracking and fault injection. Fault injection is especially useful for testing allocation failures.

## Shared core functionality

| Feature | Purpose |
| --- | --- |
| Status codes | Common success and error values, such as `CDS_OK` and `CDS_ERR_ALLOC`. |
| Error descriptions | Convert status codes into readable messages. |
| Checked arithmetic | Prevent overflow when calculating allocation sizes. |
| Alignment utilities | Help allocators and containers correctly align memory. |
| Common callbacks | Shared comparison, hashing and destruction types when needed. |

Return errors to callers rather than terminating the application or printing unsolicited messages. Failed operations should preserve valid state.

## Testing

Use Unity for unit tests and CTest for execution through CMake. Keep testing dependencies separate from the library itself.

- Organise tests by module, such as `tests/memory/`.
- Cover normal operations, boundary cases and allocation failures.
- Use AddressSanitizer and UndefinedBehaviorSanitizer during development.
- Run tests automatically in GitHub Actions when CI is introduced.

CTest already provides terminal filtering; a custom test runner or GUI is not required initially.

```bash
ctest --test-dir build --output-on-failure
ctest --test-dir build -R memory --output-on-failure
```

These commands assume tests have been registered and named accordingly; use the configured build directory (for example `build/debug` with presets).

## Benchmarking

Keep performance measurements separate from correctness tests. Start with a simple terminal-based benchmark executable that compares heap and arena allocation using equivalent workloads. Report elapsed time, throughput and memory usage where practical. Run optimised builds without sanitizers. Add exports or a more advanced framework only when needed.

## Initial work items

- [ ] Define shared status codes and error descriptions.
- [ ] Define allocator interface and memory contracts (alignment, lifetime and resizing).
- [ ] Implement checked arithmetic and alignment helpers.
- [ ] Implement the default heap allocator and allocation wrappers.
- [ ] Implement the arena allocator.
- [ ] Set up Unity, CTest and sanitizer builds.
- [ ] Test allocator behaviour, including allocation failures.
- [ ] Add basic allocator benchmarks.

Testing infrastructure can be developed in parallel with the allocator work.

## Next steps

Once the core is usable, introduce reusable storage primitives (buffers, fixed arrays and spans), followed by vectors and other data structures. Add algorithms and specialised allocators gradually as the project evolves.

Exact API signatures and implementation details should be agreed upon in the relevant GitHub issues before coding.
