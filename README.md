# Mini Compiler

A mini compiler written in C that processes a small arithmetic language through four classic compiler phases: lexical analysis, syntactic analysis, semantic analysis, and code generation.

Built from scratch with no external dependencies.

## Features

- **Lexer** — tokenizes source text into a typed token stream
- **Parser** — recursive descent parser that builds an abstract syntax tree (AST)
- **Semantic analyzer** — catches use-before-assign errors and constant division by zero; populates a symbol table
- **Code generator** — emits instructions for a stack-based virtual machine and executes them immediately

## Language

The compiler accepts a small expression language with integer arithmetic and variable assignment.

```
// Comments are supported
x = 5 + 3 * 2;       // operator precedence respected: x = 11
y = x - 4;            // y = 7
z = (x + y) * 2;      // parentheses work: z = 36
print z;              // prints: 36
```

**Supported constructs:**
- Integer literals
- Variable assignment: `name = expr;`
- Arithmetic: `+`, `-`, `*`, `/`
- Parenthesized expressions
- Print statement: `print expr;`
- Single-line comments: `// ...`

**Grammar (EBNF):**
```
program  → stmt* EOF
stmt     → IDENT '=' expr ';'
         | 'print' expr ';'
expr     → term  (( '+' | '-' ) term)*
term     → factor (( '*' | '/' ) factor)*
factor   → INT | IDENT | '(' expr ')'
```

## Build

```bash
make
```

Requires GCC and `make`. Compiled with `-Wall -Wextra -std=c99`.

## Usage

```bash
# Run the built-in demo
./compiler

# Compile and run a source file
./compiler sample.mc
```

## Example output

Given `sample.mc`:
```
a = 10;
b = 3;
c = a * b + 5;
print c;
```

The compiler prints each phase:

```
── Phase 1: Lexer ─────────────────────────────────
  IDENT        'a'
  ASSIGN       '='
  INT          '10'  val=10
  ...

── Phase 2: Parser (AST) ──────────────────────────
PROGRAM (4 stmts)
  ASSIGN(a)
    INT(10)
  ASSIGN(b)
    INT(3)
  ASSIGN(c)
    BINOP('+')
      BINOP('*')
        IDENT(a)
        IDENT(b)
      INT(5)
  PRINT
    IDENT(c)

── Phase 3: Semantic analysis ─────────────────────
[Semantic] OK — 3 symbol(s) defined

── Phase 4: Code generation & execution ───────────

── Generated instructions ─────────────────────────
    0  PUSH  10
    1  STORE a
    2  PUSH  3
    3  STORE b
    4  LOAD  a
    5  LOAD  b
    6  MUL
    7  PUSH  5
    8  ADD
    9  STORE c
   10  LOAD  c
   11  PRINT

── Program output ─────────────────────────────────
35
```

## Project structure

```
.
├── compiler.h    # shared types and prototypes
├── lexer.c       # lexical analyzer
├── parser.c      # recursive descent parser + AST
├── semantic.c    # semantic analyzer + symbol table
├── codegen.c     # code generator + stack-based VM
├── main.c        # compiler driver
├── Makefile
└── sample.mc     # example source file
```

## Virtual machine instruction set

| Instruction | Description |
|---|---|
| `PUSH n` | Push integer `n` onto the stack |
| `LOAD x` | Push the current value of variable `x` |
| `STORE x` | Pop the top of the stack and store it in `x` |
| `ADD` | Pop two values, push their sum |
| `SUB` | Pop two values, push their difference |
| `MUL` | Pop two values, push their product |
| `DIV` | Pop two values, push their quotient |
| `PRINT` | Pop the top of the stack and print it |

## Error handling

The compiler catches errors at three different phases.

**Lexer errors** — unknown characters cause the lexer to print a warning and emit an EOF, stopping compilation early.

```
@x = 5;
[Lexer] Unknown character: '@'
```

**Parser errors** — malformed syntax causes an immediate error with the unexpected token shown.

```
x = 5 + ;        → [Parser] Unexpected token in expression: ';'
x = (5 + 3;      → [Parser] Expected ')', got ';'
5 = x;           → [Parser] Expected statement, got '5'
x = 5            → [Parser] Expected ';', got 'EOF'
```

**Semantic errors** — the analyzer walks the full AST before aborting, so it reports all errors in one pass rather than stopping at the first one.

```
// Use before assignment
print y;
→ [Semantic] Error: variable 'y' used before assignment

// Constant division by zero
x = 10 / 0;
→ [Semantic] Error: division by zero
```

**Runtime errors** — caught by the VM during execution.

```
// Division by zero from a variable (not caught at compile time)
x = 0;
y = 10 / x;
→ [VM] Runtime division by zero

// Should never happen with valid semantic output, included as a safety net
→ [VM] Stack overflow
→ [VM] Stack underflow
→ [VM] Undefined variable: x
```

## Known limitations

- **Integers only** — no floats, strings, or booleans
- **No control flow** — `if`, `else`, and `while` are not supported
- **No functions** — single flat scope only, no user-defined functions
- **No unary operators** — `-x` and `!x` are not valid; use `0 - x` as a workaround
- **Variable-driven division by zero** is not caught at compile time, only at runtime
- **Identifiers** are limited to 63 characters; integer overflow follows C `int` behavior on the host platform
