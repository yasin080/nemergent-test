#!/usr/bin/env bash
#
# Tests the program from the outside: exit status, what goes to stdout and to
# stderr, and every line of the printed lists.
#
# Usage: tests/integration.sh [path/to/number_lists]

set -u

BIN=${1:-./number_lists}
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

passed=0
failed=0

fail() {
	failed=$((failed + 1))
	printf 'FAIL: %s\n' "$1" >&2
}

pass() {
	passed=$((passed + 1))
}

run() {
	"$BIN" "$@" >"$TMP/out" 2>"$TMP/err"
	code=$?
}

# Wrong arguments: exit status 1, nothing on stdout, error and usage on stderr.
expect_usage_error() {
	local name="$1"
	shift
	run "$@"
	if [ "$code" -ne 1 ]; then
		fail "$name: exit status $code, expected 1"
	elif [ -s "$TMP/out" ]; then
		fail "$name: wrote to stdout"
	elif ! grep -q '^Error: ' "$TMP/err" || ! grep -q '^Usage: ' "$TMP/err"; then
		fail "$name: stderr has no error message or no usage"
	else
		pass
	fi
}

# Valid run: checks the headers, positions, signs, order, int range and total.
expect_valid_output() {
	local threads=$1 count=$2
	run "$threads" "$count"
	if [ "$code" -ne 0 ]; then
		fail "$threads x $count: exit status $code, expected 0"
		return
	fi
	if [ -s "$TMP/err" ]; then
		fail "$threads x $count: wrote to stderr"
		return
	fi
	if ! awk -v total=$((threads * count)) '
		function problem(message) { print message > "/dev/stderr"; bad = 1; exit 1 }
		$0 == "Negative numbers:" {
			if (section != 0) problem("negative header out of place")
			section = 1; position = 0; has_previous = 0; next
		}
		$0 == "Positive numbers:" {
			if (section != 1) problem("positive header out of place")
			section = 2; position = 0; has_previous = 0; next
		}
		{
			if (section == 0) problem("line before the first header: " $0)
			if ($0 !~ /^\[[0-9]+\] -?[0-9]+$/) problem("bad line: " $0)
			if (substr($1, 2, length($1) - 2) + 0 != position) problem("wrong position: " $0)
			value = $2 + 0
			if (section == 1 && value >= 0) problem("not negative: " $0)
			if (section == 2 && value <= 0) problem("not positive: " $0)
			if (value < -2147483648 || value > 2147483647) problem("out of int range: " $0)
			if (has_previous && value < previous) problem("not ascending: " $0)
			previous = value; has_previous = 1; position++; printed++
		}
		END {
			if (bad) exit 1
			if (section != 2) problem("missing a header")
			if (printed != total) problem("printed " printed " numbers, expected " total)
		}' "$TMP/out"; then
		fail "$threads x $count: wrong output"
		return
	fi
	pass
}

# --- wrong arguments -----------------------------------------------------------
expect_usage_error "no arguments"
expect_usage_error "one argument" 4
expect_usage_error "three arguments" 4 5 6
expect_usage_error "empty argument" "" 5
expect_usage_error "letters" abc 5
expect_usage_error "letters after the number" 5 10abc
expect_usage_error "decimal" 4.5 2
expect_usage_error "space before" " 4" 5
expect_usage_error "plus sign" +4 5
expect_usage_error "negative" -3 5
expect_usage_error "zero threads" 0 5
expect_usage_error "zero numbers" 5 0
expect_usage_error "bigger than INT_MAX" 2147483648 1
expect_usage_error "bigger than unsigned long long" 99999999999999999999999 1
expect_usage_error "total too big" 2 1073741824
expect_usage_error "both INT_MAX" 2147483647 2147483647

# --- valid runs ----------------------------------------------------------------
expect_valid_output 1 1
expect_valid_output 1 10
expect_valid_output 3 4
expect_valid_output 4 1000
expect_valid_output 64 1000
expect_valid_output 1000 10
expect_valid_output 16 100000

# --- two runs give different numbers (a new seed every time) -----------------
"$BIN" 2 100 >"$TMP/first" 2>/dev/null
"$BIN" 2 100 >"$TMP/second" 2>/dev/null
if cmp -s "$TMP/first" "$TMP/second"; then
	fail "two runs printed the same numbers"
else
	pass
fi

# --- an error writing stdout is reported (Linux only) --------------------------
if [ -w /dev/full ]; then
	"$BIN" 2 1000 >/dev/full 2>"$TMP/err"
	code=$?
	if [ "$code" -ne 1 ] || ! grep -q '^Error: writing the lists' "$TMP/err"; then
		fail "write error: exit status $code, stderr: $(cat "$TMP/err")"
	else
		pass
	fi
fi

printf 'integration tests: %d passed, %d failed\n' "$passed" "$failed"
[ "$failed" -eq 0 ]
