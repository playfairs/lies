# LIES Language RFC

## Overview

LIES stands for **LIES Isn't Exactly Standard-C**. It is a systems programming language designed to deliver the familiarity and control of C while eliminating historically unsafe, inconsistent, and painful parts of the language.

LIES is not a joke language. It is a practical design for native software, built for command-line tools, terminal applications, games, networking, compilers, and general systems development.

The intent of this document is to provide a complete, self-consistent language and compiler design blueprint that can be implemented immediately.

---

## Phase 1 — Language Design

### Core philosophy

1. **Familiar systems semantics**
   - Write code that feels like C but avoids legacy traps.
   - Control memory and performance explicitly.
2. **Explicitness over implicit magic**
   - No hidden promotion, no contextual type conversions without programmer intent.
3. **Safe defaults, opt-in power**
   - Default constructs avoid undefined behavior where possible.
   - Explicit expressiveness remains available for low-level code.
4. **Simple orthogonal features**
   - Language constructs should compose cleanly.
   - Avoid overloading syntax with conflicting meanings.
5. **Compile-time clarity**
   - Make compile-time evaluation and module resolution explicit and deterministic.

### Goals

- Provide a modern C-like syntax that is easy for experienced C programmers to learn.
- Remove historical C footguns: implicit integer promotion, unchecked pointer arithmetic, unbounded macros, implicit declarations, and weak name resolution.
- Support safe, predictable interop with native ABIs.
- Enable deterministic compilation, modular dependency resolution, and explicit scope control.
- Support low-level programming and performance-critical systems code.
- Ship a simple and maintainable compiler pipeline.

### Non-goals

- C compatibility as a target. LIES is not meant to be a drop-in replacement for existing C code.
- Full C++-style meta-programming or inheritance. No class hierarchy, no virtual dispatch baked into the language.
- Automatic memory management as a default. Manual and explicit ownership is preferred.
- A hybrid interpreted runtime. The language targets ahead-of-time native compilation.

### Language specification

LIES is a statically typed, compiled language with the following core elements:

- Lexical binding of values, functions, and types.
- First-class pointers, arrays, slices, and unions.
- Explicit memory ownership semantics through raw pointers and optional `owned`/`borrowed` hints.
- A nominal type system for structs, enums, and unions.
- A module system that maps source files to importable namespaces.
- Compile-time evaluation with `const` and `comptime` declarations.
- A standard library exposed as explicit modules.

### Type system

LIES uses a mostly structural type system for expressions and a nominal system for user-defined composite types.

#### Primitive types

- `u8`, `u16`, `u32`, `u64`
- `i8`, `i16`, `i32`, `i64`
- `f32`, `f64`
- `bool`
- `char` (UTF-8 code unit)
- `void`

#### Derived types

- `T*` — raw pointer to `T`
- `T[]` — fixed-size array of `T`
- `[]T` — slice view into contiguous `T`
- `struct` — nominal composite type
- `enum` — tagged union with discriminant
- `union` — raw union without implicit tagging
- function types: `fn (params) -> ret`

#### Type rules

- All expressions have a static type determined at compile time.
- Implicit conversions occur only for:
  - integer literals to compatible integer types in constants and initialization.
  - `&T` to `const T*` when necessary.
- No implicit pointer-to-integer or integer-to-pointer conversion.
- Array subscripting requires a slice or pointer; fixed arrays and slices are distinct at the type level.
- `const` is part of the type system and is transitive: `const T*` is pointer to immutable `T`.

#### Type qualifiers

- `const` — immutable value or reference.
- `mut` — explicitly mutable binding or pointer target.
- `owned` / `borrowed` — semantic hints for higher-level analysis and future borrow checking.

#### Function types

- Function declarations are first-class values when referenced by name.
- Function pointer types must explicitly match parameter and return types.
- There is no implicit variadic function promotion.

### Memory model

LIES models memory explicitly and deterministically.

#### Heap and stack

- The stack is for value and local storage.
- The heap is accessed explicitly through allocator APIs in the standard library.
- There is no hidden stack-to-heap promotion.

#### Pointers and aliasing

- Raw pointers `T*` behave like C pointers but with no implicit arithmetic beyond array indexing and pointer difference.
- `const T*` prohibits mutation through the pointer.
- `owned T*` and `borrowed T*` are treated as aliasing metadata for analysis, not distinct runtime representations.
- Pointer arithmetic is explicit using the `offset` intrinsic or `ptr + n` syntax when supported.

#### Undefined behavior and safety

LIES intentionally narrows undefined behavior in language semantics where possible:

- Accessing out-of-bounds arrays/slices is undefined unless guarded by explicit bounds checks.
- Dereferencing a null pointer is undefined.
- Use-after-free and double-free remain undefined unless the compiler performs borrow checking in later versions.
- Arithmetic overflow on signed integers is defined to wrap for `i*` and saturate/diagnose only with explicit intrinsics.

### Module system

LIES modules are file-based, with an import syntax that avoids macro-style global namespace pollution.

#### Module unit

- Every source file is a module.
- The module name is derived from the file path relative to the module root.
- `module` declarations are optional; if omitted, the module path is inferred from the file system.

#### Imports

- Use `import foo.bar;` to bring module `foo.bar` into scope.
- Use `from foo.bar import Baz, qux;` to import selected symbols.
- `import foo.bar as fb;` is supported for aliasing.

#### Visibility

- Public symbols are declared with `pub`.
- Private symbols remain file-local.
- Exported API is explicit; there is no default global export.

#### Example

```lies
module sys.io;

pub fn print(msg: []u8) {
    // implementation
}
```

```lies
import sys.io;

fn main() {
    io.print("hello".as_bytes());
}
```

### Standard library philosophy

The standard library is intentionally small and standardizes common systems abstractions while keeping the core language lean.

- Provide explicit modules: `std.mem`, `std.io`, `std.fs`, `std.net`, `std.os`, `std.text`, `std.math`.
- Avoid a large monolithic runtime.
- Keep the standard library implementation separate from the compiler frontend.
- Expose low-level primitives and safe wrappers.
- Standard library APIs should favor explicit error handling and deterministic behavior.

### Error handling model

LIES uses explicit return-value-based error handling at language level.

#### Primary mechanisms

- `Result<T, E>` — generic result type for recoverable errors.
- `Option<T>` — optional value type for nullable-like patterns.
- `try` expression — syntactic sugar for `Result` propagation.
- `panic` — aborting error path for unrecoverable conditions.

#### Example

```lies
pub fn open_file(path: []u8) -> Result<File, IOError> {
    let result = std.fs.open(path);
    try result;
}
```

#### Justification

- Return-value error handling is predictable and composable.
- It avoids hidden exception-control-flow costs.
- It keeps the language small and interoperable with C-style ABIs.

### Build model

LIES uses a file-oriented build model with explicit module dependencies.

- Source files compile into object files.
- Modules are resolved by filename and `import` declarations.
- The compiler emits object code and metadata for linking.
- A simple build manifest (`lies.toml` or `build.lies`) is recommended for larger projects, but initial versions may rely on existing build systems.
- Linker invocation is explicit and separate from compilation.

### ABI strategy

LIES targets native ABIs with explicit calling convention control.

- Function ABI defaults to the platform C ABI.
- `extern` functions declare external linkage and C-compatible ABI.
- `pub extern fn` exports symbols for linkage.
- Parameter passing follows natural layout for scalar and pointer types.
- Struct layout uses standard layout without implicit padding optimizations beyond platform defaults.

#### Interop

- Compatible with C for `extern` functions and raw data layout.
- No direct compatibility guarantee for user-defined tuple-like structs outside `pub extern` layout.
- Pointers and primitive types map directly to native machine representations.

---

## Phase 2 — Turing completeness

LIES is designed to be Turing-complete. The language includes the necessary computational constructs:

- mutable state via variables
- arithmetic operators
- conditional branching
- function definitions
- unbounded loops

### Example: factorial with recursion

```lies
fn factorial(n: i64) -> i64 {
    if n <= 1 {
        return 1;
    }
    return n * factorial(n - 1);
}

fn main() -> i32 {
    let result: i64 = factorial(10);
    return 0;
}
```

### Example: while loop

```lies
fn main() -> i32 {
    let mut sum: i64 = 0;
    let mut i: i64 = 0;
    while i < 1000000 {
        sum = sum + i;
        i = i + 1;
    }
    return 0;
}
```

### Formal demonstration

A language is Turing-complete if it can simulate a Turing machine by representing arbitrary computation through state, branching, and unbounded control flow.

LIES supports:

- unbounded memory in the form of heap-allocated arrays and pointer dereferences.
- finite control with `if` and `while`.
- arbitrary computation through functions and loops.

Therefore, LIES can represent any computable function, satisfying Turing completeness.

---

## Phase 3 — Language features

### Variables and constants

- `let x: i32 = 5;` — immutable local binding.
- `let mut x: i32 = 5;` — mutable local binding.
- `const pi: f64 = 3.1415926535;` — compile-time constant.
- `comptime let size: usize = 128;` — compile-time evaluated binding.

### Functions

```lies
pub fn add(a: i32, b: i32) -> i32 {
    return a + b;
}

fn main() -> i32 {
    let result = add(1, 2);
    return 0;
}
```

### Structs

```lies
pub struct Point {
    x: f64,
    y: f64,
}

fn translate(p: Point, dx: f64, dy: f64) -> Point {
    return Point { x: p.x + dx, y: p.y + dy };
}
```

### Enums

```lies
pub enum Color {
    Red,
    Green,
    Blue,
    Rgb(u8, u8, u8),
}
```

### Unions

```lies
pub union Number {
    i: i64,
    u: u64,
    f: f64,
}
```

### Arrays and slices

```lies
let nums: [4]i32 = [1, 2, 3, 4];
let view: []i32 = nums[0..4];
```

### Pointers

```lies
let mut value: i32 = 42;
let ptr: i32* = &value;
*ptr = 43;
```

### Modules and imports

```lies
module net.tcp;

pub fn connect(addr: []u8) -> Result<Socket, Error>;
```

```lies
import net.tcp as tcp;

fn main() {
    let socket = tcp.connect("127.0.0.1:8080".as_bytes());
}
```

### Conditionals

```lies
if x < 0 {
    x = -x;
} else if x == 0 {
    // branch
} else {
    // branch
}
```

### Loops

- `while`
- `for` over ranges and slices
- `loop` for infinite loops

```lies
for i in 0..10 {
    print(i);
}
```

### Pattern matching

LIES supports limited pattern matching on tagged enums and tuples.

```lies
match value {
    Some(v) => print(v),
    None => print("none"),
}
```

### Generics

LIES supports generic types and functions with explicit parameters.

```lies
pub struct Optional<T> {
    is_some: bool,
    value: T,
}

pub fn identity<T>(value: T) -> T {
    return value;
}
```

### Compile-time evaluation

Compile-time evaluation is supported through `const` and `comptime`.

```lies
comptime fn factorial(n: i64) -> i64 {
    if n <= 1 {
        return 1;
    }
    return n * factorial(n - 1);
}

const FACT_10: i64 = factorial(10);
```

---

## Phase 4 — Complete grammar

### Lexical grammar

LIES tokens are defined as: identifiers, keywords, literals, operators, punctuation, and comments.

#### Tokens

- Keywords: `module`, `import`, `pub`, `fn`, `struct`, `enum`, `union`, `const`, `comptime`, `let`, `mut`, `if`, `else`, `while`, `for`, `loop`, `match`, `return`, `break`, `continue`, `true`, `false`, `null`, `extern`, `Result`, `Option`, `as`, `in`, `sizeof`, `type`
- Identifiers: `[A-Za-z_][A-Za-z0-9_]*`
- Integer literals: decimal and hex
- Floating literals: `123.45`, `1e10`
- String literals: double-quoted with escapes
- Char literals: single-quoted
- Operators: `+`, `-`, `*`, `/`, `%`, `==`, `!=`, `<`, `<=`, `>`, `>=`, `&&`, `||`, `!`, `&`, `|`, `^`, `<<`, `>>`, `=`, `+=`, `-=`, `*=`, `/=`, `->`, `::`, `.`
- Delimiters: `;`, `,`, `:`, `(`, `)`, `{`, `}`, `[`, `]`
- Comments: `// ...` and `/* ... */`

### Parser grammar

The parser grammar is designed to be LL(1)-friendly with explicit precedence rules for expressions.

#### High-level structure

- `translation_unit ::= { declaration }`
- `declaration ::= module_decl | import_decl | item_decl`
- `item_decl ::= fn_decl | struct_decl | enum_decl | union_decl | const_decl | type_alias_decl`

#### Expressions

- `expression ::= assignment_expr`
- `assignment_expr ::= logical_or_expr [ assign_op assignment_expr ]`
- `logical_or_expr ::= logical_and_expr { '||' logical_and_expr }`
- `logical_and_expr ::= equality_expr { '&&' equality_expr }`
- `equality_expr ::= relational_expr { ('==' | '!=') relational_expr }`
- `relational_expr ::= additive_expr { ('<' | '<=' | '>' | '>=') additive_expr }`
- `additive_expr ::= multiplicative_expr { ('+' | '-') multiplicative_expr }`
- `multiplicative_expr ::= unary_expr { ('*' | '/' | '%') unary_expr }`
- `unary_expr ::= [ ('+' | '-' | '!' | '&' | '*') ] postfix_expr`
- `postfix_expr ::= primary_expr { postfix_op }`
- `primary_expr ::= identifier | literal | '(' expression ')' | array_literal | struct_literal | match_expr | call_expr`

### Formal EBNF grammar

```ebnf
translation_unit ::= { declaration } ;
declaration ::= module_decl | import_decl | item_decl ;
module_decl ::= 'module' module_path ';' ;
import_decl ::= 'import' module_path [ 'as' identifier ] ';' | 'from' module_path 'import' import_list ';' ;
item_decl ::= fn_decl | struct_decl | enum_decl | union_decl | const_decl | type_alias_decl ;
fn_decl ::= [ 'pub' ] 'fn' identifier '(' [ param_list ] ')' [ '->' type ] block ;
param_list ::= param { ',' param } ;
param ::= identifier ':' type ;
struct_decl ::= [ 'pub' ] 'struct' identifier '{' field_list '}' ;
enum_decl ::= [ 'pub' ] 'enum' identifier '{' enum_variant_list '}' ;
union_decl ::= [ 'pub' ] 'union' identifier '{' field_list '}' ;
field_list ::= [ field { ',' field } ] ;
field ::= identifier ':' type ;
const_decl ::= 'const' identifier ':' type '=' expression ';' ;
type_alias_decl ::= 'type' identifier '=' type ';' ;
match_expr ::= 'match' expression '{' match_arm { match_arm } '}' ;
match_arm ::= pattern '=>' expression ;
pattern ::= identifier | literal | '_' | tuple_pattern | enum_pattern ;
array_literal ::= '[' [ expression { ',' expression } ] ']' ;
struct_literal ::= identifier '{' [ field_init { ',' field_init } ] '}' ;
field_init ::= identifier ':' expression ;
call_expr ::= primary_expr '(' [ call_arg_list ] ')' ;
call_arg_list ::= expression { ',' expression } ;
type ::= simple_type | pointer_type | array_type | slice_type | fn_type ;
simple_type ::= identifier ;
pointer_type ::= type '*' ;
array_type ::= '[' integer_literal ']' type ;
slice_type ::= '[]' type ;
fn_type ::= 'fn' '(' [ param_type_list ] ')' '->' type ;
param_type_list ::= type { ',' type } ;
block ::= '{' { statement } '}' ;
statement ::= declaration | expression_statement | if_statement | while_statement | for_statement | return_statement | break_statement | continue_statement ;
expression_statement ::= expression ';' ;
if_statement ::= 'if' expression block [ 'else' ( block | if_statement ) ] ;
while_statement ::= 'while' expression block ;
for_statement ::= 'for' identifier 'in' range_expr block ;
return_statement ::= 'return' [ expression ] ';' ;
range_expr ::= expression '..' expression ;
```

---

## Phase 5 — Compiler design

### Compiler pipeline

The LIES compiler is composed of the following stages:

1. **Source** — raw text files.
2. **Lexer** — tokenizes source text into lexical tokens.
3. **Parser** — constructs an untyped AST.
4. **Semantic analysis** — resolves symbols, imports, and declarations.
5. **Typed AST** — annotates AST nodes with type information.
6. **IR generation** — lowers typed AST into an intermediate representation.
7. **Optimization** — performs target-independent passes.
8. **Backend** — emits object code or target-specific IR.
9. **Linker** — merges object files and resolves symbols.
10. **Executable** — native binary.

### Lexer

Responsible for:

- splitting source into tokens
- handling comments, string escapes, and numeric literals
- producing location-aware tokens for diagnostics

### Parser

Responsible for:

- consuming tokens using recursive descent
- building an AST for declarations and expressions
- retaining source locations on every node

### AST

The AST is a tree of nodes representing grammar constructs:

- translation unit
- declarations (`fn`, `struct`, `enum`, `union`, `const`)
- statements and expressions
- types and patterns

The AST is intentionally simple and close to source structure.

### Semantic analysis

Responsible for:

- symbol resolution and scope management
- type name lookup and primitive type mapping
- module and import resolution
- declaration ordering and visibility
- checking for redeclarations and illegal shadowing

### Type checking

Responsible for:

- expression type inference and validation
- assignment compatibility checks
- function call argument matching
- type conversion/qualification rules
- generic instantiation and monomorphization

### Symbol resolution

- Maintain per-module symbol tables.
- Resolve names to declarations.
- Distinguish private and public visibility.
- Allow qualified module references.

### Module resolution

- Locate module files from import paths.
- Convert file path to module namespace.
- Avoid cyclic imports by detecting dependency cycles.
- Cache parsed module ASTs.

### IR generation

Initial IR is a medium-level SSA-like representation that captures control flow and operations.

- Basic blocks
- Typed registers
- Control-flow edges
- Function calls, loads, stores, branch instructions

### Optimization passes

- constant folding
- dead code elimination
- copy propagation
- simple inlining for small functions

### Backend

Responsible for:

- mapping IR to native assembly or LLVM IR
- emitting object files and symbol tables
- handling calling conventions and ABI details

---

## Phase 6 — Backend strategy

### Option: C--

C-- is a low-level portable intermediate language designed to be a compilation target for compilers. While it simplifies backend implementation by providing a small language close to machine semantics, it is not widely supported or maintained.

- Complexity: medium, but requires a separate toolchain and runtime assumptions.
- Maintainability: poor unless you are already invested in a mature C-- implementation.
- Portability: reasonable, but the ecosystem is small.
- Performance: depends on the existing C-- backend.
- Implementation cost: moderate if a suitable backend exists, high otherwise.

### Option: LLVM IR

LLVM IR is a stable, well-supported backend target.

- Complexity: moderate. The compiler needs to generate LLVM IR and use LLVM APIs or emit text.
- Maintainability: good, because LLVM handles platform code generation, optimization, and linking.
- Portability: excellent across CPUs and OSes.
- Performance: excellent, due to LLVM optimizations.
- Implementation cost: higher up front, but pays off through reuse.

### Option: custom IR

A custom IR gives maximal control.

- Complexity: high, because you must implement lowering and optimization.
- Maintainability: moderate; good if designed cleanly, but more work to support new targets.
- Portability: depends on backend targets.
- Performance: good if tuned, but requires effort.
- Implementation cost: high.

### Option: custom machine-code backend

A direct machine-code backend is the most expensive.

- Complexity: very high.
- Maintainability: difficult.
- Portability: low unless multiple backends are written.
- Performance: can be excellent, but at high cost.
- Implementation cost: prohibitive for version 1.

### Recommendation

For an initial production compiler, use **LLVM IR**.

Advantages:

- offloads machine-code generation and optimization.
- provides a path to multiple architectures quickly.
- simplifies ABI concerns and object file emission.

For later versions, a custom IR may be introduced internally, but LLVM is the best bootstrap target.

If a lighter bootstrap is required, a minimal custom IR can be used inside the compiler and then emitted to LLVM IR in the backend.

### Why not C--?

C-- is not appropriate for this project because it is not widely supported and would increase dependency risk. LLVM already supplies a mature portable compilation backend.

---

## Phase 7 — Implementation language

### Primary implementation language

Use **C++** for the compiler implementation.

- C++ gives direct control over memory and CPU resources.
- It interoperates well with LLVM APIs.
- It is familiar to systems programmers and fits the compiler toolchain model.

### Standard version

Choose **C++23**.

- Modern language features: `std::span`, `constexpr` improvements, `std::source_location`, and safer initialization.
- `std::string_view` and `std::filesystem` improve path handling.
- The compiler code remains readable and maintainable.

### Build system

Use **CMake**.

- Cross-platform support.
- Works with common IDEs and CI systems.
- Supports incremental builds and test integration.

### Testing framework

Start with a simple custom test harness within the repository.

- Avoid dependencies on external testing frameworks in version 0.1.
- Use `ctest` for integration.
- When the project grows, adopt a lightweight header-only framework like Catch2 or doctest.

### Dependency strategy

- Minimize external dependencies.
- Prefer standard library facilities.
- Use LLVM as an external dependency only once backend design is ready.
- Keep the compiler bootstrap independent of LLVM for front-end development.

---

## Phase 8 — Repository design

### Root structure

- `CMakeLists.txt` — top-level build definition.
- `README.md` — project summary and getting started.
- `docs/` — design documents, language RFC, and architecture notes.
- `examples/` — example LIES sources and reference programs.
- `src/compiler/` — compiler source tree.
- `tests/` — compiler validation and regression tests.

### Directory ownership and purpose

- `src/compiler/`
  - purpose: compiler frontend implementation, parser, lexer, AST, semantic analysis, and backend integration.
  - ownership: compiler team.
  - dependencies: standard C++ library, optional LLVM.

- `docs/`
  - purpose: language design, RFCs, and architectural decisions.
  - ownership: language design team.
  - dependencies: none.

- `tests/`
  - purpose: unit and integration tests for compiler behavior.
  - ownership: compiler team.
  - dependencies: standard library and custom harness.

- `examples/`
  - purpose: sample LIES programs.
  - ownership: language designers and users.
  - dependencies: none.

### Repository tree

```
lies/
├── CMakeLists.txt
├── README.md
├── docs/
│   └── lies-rfc.md
├── examples/
├── src/
│   └── compiler/
│       ├── ast.cpp
│       ├── ast.hpp
│       ├── lexer.cpp
│       ├── lexer.hpp
│       ├── main.cpp
│       ├── parser.cpp
│       └── parser.hpp
└── tests/
    └── test_basic.cpp
```

---

## Phase 9 — Source file design

### `src/compiler/main.cpp`

- responsibility: driver entrypoint.
- public API: command-line compiler invocation.
- dependencies: lexer, parser, AST.
- behavior: read file, lex, parse, print AST summary.

### `src/compiler/lexer.hpp`

- responsibility: token definitions and lexical scanning.
- public API: `Lexer` and `Token` types.
- dependencies: standard string utilities.

### `src/compiler/lexer.cpp`

- responsibility: implement tokenization.
- public API: `Lexer::next_token()`.
- dependencies: `lexer.hpp`.

### `src/compiler/parser.hpp`

- responsibility: parser interface and AST builder.
- public API: `Parser` and parse entrypoints.
- dependencies: `lexer.hpp`, `ast.hpp`.

### `src/compiler/parser.cpp`

- responsibility: parse source tokens into AST.
- public API: `Parser::parse_translation_unit()`.
- dependencies: `parser.hpp`, `lexer.hpp`, `ast.hpp`.

### `src/compiler/ast.hpp`

- responsibility: AST node definitions.
- public API: node classes and pretty-print support.
- dependencies: standard containers.

### `src/compiler/ast.cpp`

- responsibility: AST helpers and printing.
- public API: `print_ast()`.
- dependencies: `ast.hpp`.

### `tests/test_basic.cpp`

- responsibility: validate lexer and parser on representative input.
- public API: test executable.
- dependencies: compiler headers.

---

## Phase 10 — Bootstrap plan

### Version 0.1 — lexer, parser, AST

Milestones:

1. Implement lexer with token categories, comments, and literals.
2. Build recursive-descent parser for declarations, expressions, and statements.
3. Define AST node types and source location metadata.
4. Add CLI driver and basic test harness.

### Version 0.2 — semantic analysis

Milestones:

1. Add symbol tables and module scopes.
2. Implement primitive type resolution and type names.
3. Validate declarations and detect duplicate symbols.
4. Add import/module resolution support.

### Version 0.3 — code generation

Milestones:

1. Introduce a typed AST or MIR stage.
2. Implement simple LLVM IR backend or a custom IR lowerer.
3. Emit object files and support native function declarations.
4. Add a simple linker integration path.

### Version 0.4 — standard library

Milestones:

1. Define core `std` modules and APIs.
2. Implement memory, I/O, and string primitives.
3. Add interoperability with platform libc where appropriate.
4. Provide example applications.

### Version 1.0 — self-hosting goals

Milestones:

1. Stabilize language syntax and semantics.
2. Implement full generic instantiation and compile-time evaluation.
3. Port compiler frontend to LIES if feasible.
4. Publish documentation, package manager notes, and cross-platform build targets.

### Implementation order

1. Design lexer and parser.
2. Build AST and driver.
3. Add semantic analysis and symbol resolution.
4. Prototype backend with LLVM or custom IR.
5. Define standard library surface and examples.
6. Stabilize language RFC and repository structure.

---

## Closing summary

LIES is a practical systems language with a C-like feel, explicit semantics, and a modular compiler architecture. This repository is designed to bootstrap the compiler while keeping the language design grounded in real implementation choices.

The language design and repository structure above are sufficient for an experienced compiler engineer to begin implementing LIES immediately.
