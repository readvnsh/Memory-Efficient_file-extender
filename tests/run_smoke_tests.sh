#!/usr/bin/env bash
# Smoke tests for the Versioned File Indexer.
#
# Builds the project (if not already built) and runs each supported
# query type against the sample logs in tests/sample_data, checking
# that the program exits successfully and produces the expected
# section headers. This is a lightweight sanity check, not a full
# unit test suite.

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN="$ROOT_DIR/build/analyzer"
DATA_DIR="$ROOT_DIR/tests/sample_data"

pass=0
fail=0

check() {
    local description="$1"
    local expected_substring="$2"
    shift 2
    local output
    if output=$("$@" 2>&1); then
        if echo "$output" | grep -q "$expected_substring"; then
            echo "PASS: $description"
            pass=$((pass + 1))
        else
            echo "FAIL: $description (missing '$expected_substring')"
            echo "$output"
            fail=$((fail + 1))
        fi
    else
        echo "FAIL: $description (non-zero exit)"
        echo "$output"
        fail=$((fail + 1))
    fi
}

if [ ! -x "$BIN" ]; then
    echo "Binary not found at $BIN — building first..."
    make -C "$ROOT_DIR" >/dev/null
fi

check "word count query" "frequency:" \
    "$BIN" --file "$DATA_DIR/test_logs.txt" --version v1 --buffer 256 --query word --word error

check "diff query between two versions" "Difference for" \
    "$BIN" --file1 "$DATA_DIR/test_logs.txt" --version1 v1 \
           --file2 "$DATA_DIR/verbose_logs.txt" --version2 v2 \
           --buffer 256 --query diff --word error

check "top-K query" "Top 5 words" \
    "$BIN" --file "$DATA_DIR/test_logs.txt" --version v1 --buffer 256 --query top --top 5

check "case-insensitive word query" "frequency:" \
    "$BIN" --file "$DATA_DIR/test_logs.txt" --version v1 --buffer 256 --query word --word ERROR

echo ""
echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
