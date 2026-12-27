# Compiler School Project

A small educational compiler written in C. It implements tokenization, parsing,
AST construction, semantic checks, and x86-64 assembly generation.

The project follows Alex The Dev's
[How to Build a Compiler from Scratch](https://www.youtube.com/watch?v=HOe2YFnzO2I)
tutorial and separates every compiler stage into a focused module for easier
study and presentation.

The custom language uses the `.msingi` extension. This is only our source-file
extension; the compiler reads plain text and does not depend on the filename.

## Features

- Hand-written lexer and parser
- Abstract syntax tree representation
- Undefined-variable checking
- Integer input, output, addition, conditions, labels, and jumps
- String literals, string variables, and `+` string concatenation

`+` is typed: two integers add, two strings concatenate, and mixing the two in
one `+` is an error. Strings are evaluated at compile time, so string variables
become constant text in the generated program.
- FASM x86-64 assembly output for Linux
- Automated regression tests

## Requirements

- A C compiler supporting GNU C11, such as GCC or Clang
- GNU Make
- [FASM](https://flatassembler.net/) to assemble and run generated programs

Install the dependencies on Arch Linux:

```sh
sudo pacman -S base-devel fasm
```

Or on Ubuntu/Debian:

```sh
sudo apt update
sudo apt install build-essential fasm
```

## Quick start

```sh
make
make test
make program
printf '5\n' | ./program
```

Expected output:

```text
01234
```

## Compile and run a language program

The generated assembly uses FASM syntax, so install `fasm`, then run:

```sh
./compiler < program.msingi > program.asm
fasm program.asm
./program
```

You can also pass the source file directly, which compiles, assembles, and runs
it in one step:

```sh
./compiler name.msingi
```

You can also use:

```sh
make program
./program
```

`program.msingi` asks for a number and prints the integers from zero up to that
number minus one.

The compiler also accepts source directly through standard input:

```sh
printf 'output 42\n' | ./compiler > answer.asm
fasm answer.asm answer
./answer
```

## Testing

```sh
make test
```

The test suite verifies the module layout, compiler build, generated assembly,
valid programs, invalid syntax, undefined identifiers, unique conditional
labels, and an end-to-end executable when FASM is available.

## Language

```text
term        = input | identifier | integer | "text"
expression  = term | term + term
relation    = term < term
instruction = identifier = expression
            | if relation then instruction
            | goto :label
            | output term
            | :label
program     = instruction*
```

Example:

```text
n = input
i = 0
:loop
output i
i = i + 1
if i < n then goto :loop
```

## Files

- `main.c` — connects the compiler stages and runs the pipeline
- `compiler.h` — shared token, AST, parser, and function declarations
- `lexer.c` — converts source text into tokens
- `parser.c` — converts tokens into an AST
- `semantic.c` — discovers variables and checks their use
- `codegen.c` — converts the AST into FASM assembly
- `ds_impl.c` — enables the implementation contained in `ds.h`
- `ds.h` — dynamic-array and input helper used by the tutorial
- `linux.inc` and `utils.inc` — FASM runtime routines
- `program.msingi` — program written in the custom language
- `Makefile` — build commands
- `tests/run_tests.sh` — regression tests for compiler structure and behavior

## Compilation pipeline

```text
source text
    ↓ lexer
tokens
    ↓ parser
abstract syntax tree (AST)
    ↓ semantic analysis
checked AST and variable table
    ↓ code generator
FASM assembly
```

This separation makes each compiler stage independently explainable while
`main.c` remains a short overview of the entire process.

## Clean generated files

```sh
make clean
```

## Project scope

This is a deliberately small learning compiler rather than a production
language implementation. Its grammar is intentionally limited to the forms
documented above.

The tutorial reference implementation is MIT licensed; see `LICENSE`.
