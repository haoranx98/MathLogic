# MathLogic — Tseitin 3-CNF Transformation (Flex + Bison)

Homework of Math Logic and Programming Theory, re-implemented on the `flex-bison` branch using **Flex** (lexical analysis) and **Bison** (LR syntax-directed translation) to directly convert propositional logic formulas into equisatisfiable **3-CNF** via the **Tseitin transformation**.

## Supported Syntax

- **Variables**: lowercase identifiers (`a`–`z`, or `[a-z][a-z0-9_]*`)
- **Operators** (from highest to lowest precedence):
  1. `!` — Negation (right-associative)
  2. `&` — Conjunction (left-associative)
  3. `|` — Disjunction (left-associative)
  4. `$` — Implication `->` (right-associative)
  5. `=` — Equivalence `<->` (left-associative)
- **Grouping**: `( ... )`

## Architecture

- [`lexer.l`](lexer.l): Flex lexer tokenizing variables, logical connectives, parentheses, and newlines.
- [`parser.y`](parser.y): Bison LALR(1) parser with operator precedence and syntax-directed Tseitin rules.
- [`tseitin.h`](tseitin.h) / [`tseitin.cpp`](tseitin.cpp): Linear-time Tseitin 3-CNF clause emitter (handles `!`, `&`, `|`, `$`, `=` directly without exponential blowup).
- [`main.cpp`](main.cpp): CLI driver reading formulas from `file/input.txt` (or a specified path) and writing 3-CNF results to `file/output.txt`.
- [`tests/test_tseitin.cpp`](tests/test_tseitin.cpp): Automated 3-CNF structure and truth-table equisatisfiability test suite.

## Build & Test

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Run on default files (`file/input.txt` -> `file/output.txt`):

```bash
./build/MathLogic
```

Or specify custom input/output paths:

```bash
./build/MathLogic file/test.txt
./build/MathLogic file/input.txt file/output.txt
```
