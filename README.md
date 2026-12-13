# TabLang syntax parser

TabLang is a small language for describing records, tables, functions, expressions, statements, and table queries. This stage checks syntax only: Flex tokenizes the source and Bison checks it against the grammar. The parser does not perform semantic analysis or execute programs.

## Build and run

Install `g++`, Flex, Bison, and the Flex runtime library, then run:

```sh
make
./tablang examples/shop.tl
make test
```

The parser prints a success message for valid input and reports a syntax error with its line number for invalid input. Bison is run with errors enabled for shift/reduce and reduce/reduce conflicts.

## Syntax tests

`tests/test_expr_records.txt` is retained from the expressions and records work. `tests/valid_syntax.tl` covers the language constructs in the syntax requirements. The files named `invalid_*.tl` contain intentional syntax errors. `make test` checks that valid files are accepted and invalid files rejected.

## Parser structure

`tablang.l` defines lexical tokens. Ordinary names are returned as `IDENT`; previously declared record types are returned as `RECORD_NAME` so the grammar can distinguish a type declaration from a statement without conflicts. `tablang.y` defines the syntax and operator precedence without constructing an AST. `main.cpp` invokes the generated parser. The Makefile generates the Flex and Bison sources and builds the syntax checker.
