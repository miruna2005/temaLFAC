set -eu

for source in tests/test_expr_records.txt tests/valid_syntax.tl examples/shop.tl; do
    if ! ./tablang "$source"; then
        printf 'Expected valid syntax: %s\n' "$source" >&2
        exit 1
    fi
done

for source in tests/invalid_declaration_after_statement.tl tests/invalid_missing_semicolon.tl tests/invalid_nested_function.tl tests/invalid_nested_record.tl; do
    if ./tablang "$source"; then
        printf 'Expected syntax error: %s\n' "$source" >&2
        exit 1
    fi
done

printf 'All syntax tests passed.\n'
