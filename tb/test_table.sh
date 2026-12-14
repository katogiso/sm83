#!/bin/sh
set -eu
tmp=$(mktemp -d build/check-table.XXXXXX)
trap 'rm -f "$tmp/case.csv" "$tmp/error"; rmdir "$tmp"' EXIT
reject() {
    sed "$1" docs/sm83.csv > "$tmp/case.csv"
    if build/opcodes check "$tmp/case.csv" 2>"$tmp/error"; then
        echo "Accepted invalid CSV: $1" >&2
        exit 1
    fi
    grep -q "$2" "$tmp/error" || { cat "$tmp/error" >&2; exit 1; }
}
reject '2d' 'expected 512'
reject '3s/BASE,01/BASE,00/' 'duplicate opcode'
reject '2s/,1,F,/,2,F,/' 'invalid M count'
reject '/^BASE,20,/s/,2,F D/,3,F D/' 'invalid M count'
echo "PASS table missing, duplicate, taken and untaken length checks"
