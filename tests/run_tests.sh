#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."

required=(ds_impl.c compiler.h lexer.c parser.c semantic.c codegen.c)
for file in "${required[@]}"; do
    test -f "$file" || { echo "FAIL: missing $file" >&2; exit 1; }
done

obsolete=(token.h token.c lexer.h ast.h parser.h semantic.h codegen.h)
for file in "${obsolete[@]}"; do
    test ! -e "$file" || { echo "FAIL: unnecessary file still exists: $file" >&2; exit 1; }
done

if grep -Eq 'lexer_next_token|parse_instr|term_asm' main.c; then
    echo "FAIL: main.c still contains compiler stage implementations" >&2
    exit 1
fi

make clean >/dev/null
make >/dev/null

actual=$(mktemp)
trap 'rm -f "$actual"' EXIT
./compiler < program.msingi > "$actual"
cmp -s tests/expected-program.asm "$actual" || {
    echo "FAIL: sample assembly changed" >&2
    diff -u tests/expected-program.asm "$actual" || true
    exit 1
}

compile_ok() {
    printf '%s' "$2" | ./compiler > /dev/null
    echo "PASS: $1"
}

compile_fail() {
    if printf '%s' "$2" | ./compiler > /dev/null 2>&1; then
        echo "FAIL: $1 unexpectedly compiled" >&2
        exit 1
    fi
    echo "PASS: $1"
}

compile_ok "literal output" $'output 42\n'
compile_ok "addition" $'x = 2\ny = x + 3\noutput y\n'
compile_ok "string output" $'output "hello"\n'
compile_ok "string variables" $'a = "clause"\nb = "ouma"\nc = a + b\noutput c\n'
compile_ok "nested if" $'x = 1\nif x < 2 then if x < 3 then output x\n'

nested_asm=$(mktemp)
printf '%s' $'x = 1\nif x < 2 then if x < 3 then output x\n' | ./compiler > "$nested_asm"
grep -q '^\.endif0:$' "$nested_asm"
grep -q '^\.endif1:$' "$nested_asm"
rm -f "$nested_asm"
echo "PASS: nested if labels are unique"

compile_fail "invalid token" $'output @\n'
compile_fail "undefined identifier" $'output x\n'
compile_fail "mixed string and integer" $'a = "x"\nb = 1\nc = a + b\n'
compile_fail "missing then" $'if 1 < 2 output 1\n'

if command -v fasm >/dev/null 2>&1; then
    ./compiler < program.msingi > program.asm
    fasm program.asm program >/dev/null
    output=$(printf '5\n' | ./program)
    test "$output" = "01234"
    echo "PASS: FASM end-to-end sample"
else
    echo "SKIP: FASM end-to-end sample (fasm is not installed)"
fi

echo "All compiler tests passed."
