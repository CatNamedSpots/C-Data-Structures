<p align="center">
    <img src="assets/logo.svg" width="180" alt="CDS Logo">
</p>

<h1 align="center">C-Data-Structures</h1>

<p align="center">
    A modular C library for data structures, algorithms and memory management.
</p>

<p align="center">
    Open Source · Community Driven · Built in C
</p>

---

## About

C-Data-Structures (CDS) is a collaborative, open-source C library developed by university students with an interest in systems programming, algorithms and software engineering.

The project aims to provide efficient, reusable and practical implementations suitable for both educational purposes and real-world applications.

CDS will always remain free and open-source software (FOSS).

## Project Goals

- Provide efficient and generic data structures.
- Implement reusable algorithms.
- Develop flexible memory management systems.
- Maintain a consistent and intuitive public API.
- Remain portable with no external runtime dependencies.
- Encourage collaborative learning and development.

## Features

The project is currently in early development.

| Component | Planned functionality |
|---|---|
| Core | Error handling, common types and utilities |
| Memory | Allocator interfaces, heap, arena and pool allocators |
| Storage | Buffers, fixed arrays and memory views |
| Data Structures | Vectors, lists, trees, hash maps, graphs and more |
| Algorithms | Sorting, searching and graph algorithms |
| Testing | Unit testing and memory safety validation |
| Benchmarking | Performance and memory usage analysis |

## Building

### Requirements

- C17-compatible compiler
- CMake
- Ninja

### Compilation

```bash
cmake -S . -B build -G Ninja
cmake --build build
```

## Allocator examples

- [Default heap](examples/heap_allocator.c) demonstrates zero-initialised allocation, resizing and freeing.
- [Growing arena](examples/arena_allocator.c) shows pointer stability during growth and reuse after reset.
- [Custom allocator](examples/custom_allocator.c) wraps the heap with callbacks that count live allocations.

After building CDS, compile and run any of the examples from the repository root.

```bash
cc -std=c17 -Iinclude examples/heap_allocator.c build/libcds.a -o build/heap_allocator
./build/heap_allocator
```

## Storage examples

- [Buffer](examples/buffer.c) grows a string and appends a suffix after resizing.
- [Fixed array](examples/array.c) clones a scoreboard and compares scores before and after an update.
- [Span](examples/span.c) edits a slice of a local array and displays the changes through a read-only view.

After building CDS, compile and run the examples from the repository root.

```bash
cc -std=c17 -Iinclude examples/buffer.c build/libcds.a -o build/buffer
./build/buffer
cc -std=c17 -Iinclude examples/array.c build/libcds.a -o build/array
./build/array
cc -std=c17 -Iinclude examples/span.c build/libcds.a -o build/span
./build/span
```

## Testing

Contributions introducing new functionality, modifying existing behaviour or resolving bugs should include appropriate new tests for the features.

CDS uses Unity for unit testing and CTest for test execution and integration.

### Running Tests

After building the project, run the registered tests using:

```bash
ctest --test-dir build --output-on-failure
```

All existing and newly introduced tests must pass before a contribution is considered ready for merging.

AddressSanitizer (ASan) and UndefinedBehaviorSanitizer (UBSan) should be used where supported to identify memory safety issues and undefined behaviour.

Performance benchmarks should be maintained separately from correctness tests. Performance claims should be supported by reproducible benchmarks using comparable workloads and build configurations.

## Documentation

- [Style Guide](docs/STYLE_GUIDE.md)
- [Core Design](docs/core.md)
- [Storage Design](docs/design/storage.md)
- [Road Map](docs/roadmap.MD)

## Contributing

Contributions are welcome.

Before contributing, please read the style guide and relevant design documentation. New features and improvements should be discussed through GitHub Issues.

The project is intended to evolve gradually through collaboration, experimentation and continuous improvement.

## AI-Assisted Development

AI is part of the future of software development, and its use is encouraged when it supports learning and improves the quality of our work.

This is a learning project. Writing code is often the easier part; understanding the problem, designing a solution, evaluating trade-offs and proving correctness are the real challenges.

When using AI:

- Use it to learn, explore alternatives, review code and understand unfamiliar concepts rather than outsourcing entire implementations.
- Understand and be able to explain any code you contribute.
- Include reasoning behind significant design and implementation decisions in your pull requests.
- Provide meaningful tests covering expected behaviour, edge cases and failure conditions. Include benchmarks when making performance claims.
- Review and verify generated code yourself. You remain responsible for its correctness, safety and maintainability.

AI is a tool to support engineering and learning, not a replacement for either.

## License

C-Data-Structures is free and open-source software licensed under the [MIT License](LICENSE).

Anyone is free to use, modify and distribute this library for personal, educational or commercial purposes, subject to the terms of the licence.
