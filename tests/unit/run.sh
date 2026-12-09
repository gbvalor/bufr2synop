#!/usr/bin/env bash
#
# Unit tests for libbufr2tac / libbufrdeco functions.
#
# Each tests/unit/test_*.c is a standalone program that calls library
# functions directly (code table conversions, report printing, ...) and
# checks the result against what WMO-No. 306 specifies. This script compiles
# each one against an already built tree and runs it.
#
# Usage:
#   tests/unit/run.sh
#
# Environment overrides:
#   BUFR2TAC_TEST_BUILD   build tree to test (default: build/ from CMake,
#                         then build0/ from autotools)
#   CC                    C compiler (default: cc)
#   CFLAGS                extra compiler flags, e.g. the -fsanitize=... the
#                         libraries were built with (the CI sanitizer job)

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
CC="${CC:-cc}"
# word splitting wanted: CFLAGS may hold several flags
read -r -a EXTRA_CFLAGS <<<"${CFLAGS:-}"

# has_lib DIR NAME: true if DIR holds a real NAME library (.a, .so or .dylib)
has_lib() {
    local f
    for f in "$1/$2".a "$1/$2".so "$1/$2".dylib; do
        [ -e "$f" ] && return 0
    done
    return 1
}

# Locate the built libraries: CMake puts them in build/src/<lib>/, libtool in
# build0/src/<lib>/.libs/.
find_lib_dirs() {
    local root sub
    local roots=("$REPO_ROOT/build" "$REPO_ROOT/build0")
    [ -n "${BUFR2TAC_TEST_BUILD:-}" ] && roots=("$BUFR2TAC_TEST_BUILD")
    for root in "${roots[@]}"; do
        # .libs first: libtool leaves a text libX.la in the parent directory
        for sub in "/.libs" ""; do
            if has_lib "$root/src/libraries$sub" libbufr2tac &&
               has_lib "$root/src/bufrdeco$sub" libbufrdeco; then
                echo "$root/src/libraries$sub $root/src/bufrdeco$sub"
                return
            fi
        done
    done
}

read -r TAC_LIBDIR DECO_LIBDIR <<<"$(find_lib_dirs)"
if [ -z "${TAC_LIBDIR:-}" ]; then
    echo "unit: cannot find built libbufr2tac/libbufrdeco; build the project first" >&2
    echo "      (or set BUFR2TAC_TEST_BUILD)" >&2
    exit 2
fi

# Prefer the static libraries when the build has them (autotools/libtool does).
# libtool's macOS dylibs carry their absolute install path
# (/usr/local/lib/...), so a test linked against them would load an installed
# copy, or nothing at all, instead of the freshly built one.
if [ -f "$TAC_LIBDIR/libbufr2tac.a" ] && [ -f "$DECO_LIBDIR/libbufrdeco.a" ]; then
    LINK_LIBS=("$TAC_LIBDIR/libbufr2tac.a" "$DECO_LIBDIR/libbufrdeco.a" -lm)
else
    LINK_LIBS=(-L"$TAC_LIBDIR" -L"$DECO_LIBDIR"
               -Wl,-rpath,"$TAC_LIBDIR" -Wl,-rpath,"$DECO_LIBDIR"
               -lbufr2tac -lbufrdeco -lm)
fi

WORK_DIR="$(mktemp -d "${TMPDIR:-/tmp}/bufr2synop-unit.XXXXXX")"
trap 'rm -rf "$WORK_DIR"' EXIT

shopt -s nullglob
pass=0
fail=0
for src in "$SCRIPT_DIR"/test_*.c; do
    name="$(basename "$src" .c)"
    exe="$WORK_DIR/$name"
    if ! "$CC" -std=gnu99 -Wall -Wextra ${EXTRA_CFLAGS[@]+"${EXTRA_CFLAGS[@]}"} -o "$exe" "$src" \
        -I"$REPO_ROOT/src/libraries" -I"$REPO_ROOT/src/bufrdeco" \
        "${LINK_LIBS[@]}"; then
        echo "FAIL $name (does not compile)"
        fail=$((fail + 1))
        continue
    fi
    if "$exe"; then
        echo "PASS $name"
        pass=$((pass + 1))
    else
        echo "FAIL $name"
        fail=$((fail + 1))
    fi
done

echo "unit: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
