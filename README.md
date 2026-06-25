# LIES

LIES is a systems programming language designed for native applications, utilities, games, networking software, and compilers. It is intentionally familiar to experienced C programmers while removing legacy C pitfalls and providing a modern, consistent compile-time and safety-aware surface.

This repository contains the initial compiler bootstrap and the language specification.

## Project layout

- `src/compiler/` — compiler frontend and initial parser implementation
- `docs/` — language design and RFC documentation
- `tests/` — integration and unit tests for the compiler bootstrap
- `examples/` — example LIES source files and patterns

## Getting started

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

Run the compiler on a LIES source file:

```bash
./liesc examples/hello.lies
```

Run tests:

```bash
ctest --output-on-failure
```
