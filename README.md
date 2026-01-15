# B-Minor Compiler (2025 Edition)

## Project Overview
This project is a full-featured compiler for **B-Minor**, a C-like programming language designed for undergraduate compiler construction courses. The 2025 edition of B-Minor includes advanced features such as strict type checking, recursive functions, array bounds checking at runtime, and type inference.

The compiler translates B-Minor source code into **x86-64 assembly**, which can be linked with the standard C library to produce executable programs.

## Features
- **Strict Typing:** Ensures type safety with exact matches for assignments and function calls.
- **Type Inference:** Support for the `auto` keyword, allowing variable and function return types to be inferred from context.
- **Advanced Literals:** Support for decimal, hexadecimal (`0x...`), and binary (`0b...`) integers, as well as scientific notation for double-precision floats.
- **Robust Strings:** Support for common escape codes (e.g., `\n`, `\t`, `\xHH` hex escapes) and immutable strings.
- **Array Management:** Fixed-size arrays with runtime bounds checking using the `#` (length) operator. Supports both safe (`array`) and unsafe (`carray`) types.
- **Object-Code Compatibility:** Generates assembly that is compatible with standard C calling conventions, allowing integration with `printf`, `puts`, and other C library functions.

## Technical Architecture

The compiler is implemented in C and organized into several distinct stages:

### 1. Scanner (Lexical Analysis)
Uses **Flex** to tokenize source code. It handles complex patterns for identifiers, multiple integer bases, scientific notation for doubles, and escaped character/string literals.

### 2. Parser (Syntax Analysis)
Uses **Bison** (Yacc) to validate the program structure against the B-Minor grammar and construct an **Abstract Syntax Tree (AST)**. The parser is designed to handle operator precedence and resolve grammar conflicts.

### 3. Name Resolution
Traverses the AST to bind variable and function references to their declarations. It manages nested scopes using a **stack of hash tables**, ensuring correct visibility and shadowing behavior.

### 4. Typechecker
Performs semantic analysis to enforce B-Minor's strict typing rules. It uses a **two-pass approach** to support the `auto` keyword, ensuring that types are correctly inferred and consistent throughout the program.

### 5. Code Generation
Translates the validated AST into optimized x86-64 assembly. 
- **Register Management:** Efficiently manages registers using a scratch register allocator.
- **Stack Management:** Handles function activation records, local variables, and parameter passing.
- **Runtime Safety:** Implements runtime logic for array bounds checking, ensuring the program aborts safely on illegal accesses rather than exhibiting undefined behavior.

## Getting Started

### Prerequisites
- GCC (C Compiler)
- Flex (Fast Lexical Analyzer Generator)
- Bison (Yacc-compatible Parser Generator)
- Make

### Building the Compiler
To build the `bminor` compiler executable:
```bash
make
```

### Running the Compiler
The compiler supports several flags to run specific stages of the compilation process:

- **Scan:** `cat source.bminor | ./bminor --scan`
- **Parse:** `./bminor --parse source.bminor`
- **Pretty Print:** `./bminor --print source.bminor`
- **Resolve:** `./bminor --resolve source.bminor`
- **Typecheck:** `./bminor --typecheck source.bminor`
- **Compile to Assembly:** `./bminor --codegen source.bminor output.s`

### Compiling to Executable
To turn a B-Minor file into a runnable program:
```bash
./bminor --codegen program.bminor program.s
gcc -g program.s library.c -o program
./program
```

## Testing
The project includes a comprehensive suite of automated tests for each stage of the compiler.
```bash
make test
```
Or run individual test scripts:
- `./runtests_scanner.sh`
- `./runtests_parser.sh`
- `./runtests_typecheck.sh`
- `./runtests_codegen.sh`

## Author
**Derick Shi**
