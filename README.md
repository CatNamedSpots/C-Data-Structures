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

## Testing

Testing is an essential part of CDS development. Contributions introducing new functionality, modifying existing behaviour or resolving bugs should include appropriate tests.

CDS uses Unity for unit testing and CTest for test execution and integration.

### Test Requirements

Where applicable, tests should cover:

- **Expected behaviour:** Verify that operations produce the correct results under normal conditions.
- **Edge cases:** Test empty structures, zero values, boundary indices, maximum representable values and other relevant limits.
- **Invalid arguments:** Verify that invalid inputs are handled according to the documented API contract.
- **Failure conditions:** Test allocation failures, arithmetic overflow and other recoverable errors.
- **State integrity:** Verify that failed operations preserve valid state and satisfy documented failure guarantees.
- **Memory safety:** Check for memory leaks, out-of-bounds accesses, use-after-free and other invalid memory operations.
- **Regression prevention:** Include tests that reproduce fixed bugs and prevent them from being reintroduced.

### Test Quality

A valid test should:

- Have a descriptive name that clearly identifies the behaviour being tested.
- Verify observable behaviour using meaningful assertions.
- Be deterministic, repeatable and independent of other tests.
- Follow the project style guide and testing conventions.
- Properly release any resources it allocates.
- Test documented behaviour rather than relying on undocumented implementation details.

Tests should be proportionate to the complexity and risks of the functionality being tested. High test coverage alone does not guarantee correctness.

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
