#!/usr/bin/env bash
#
# Checks that each shared library exports exactly the functions marked with BUFRDECO_API or
# BUFR2TAC_API in its public header: a function marked but not exported cannot be called by
# programs, and one exported but not marked is an internal function that has leaked into the API.
#
# usage: tests/check_exports.sh [build_dir]
#   build_dir: where the libraries were built (default: build). For autotools, the top of the
#              source tree (the libraries are then in src/*/.libs).
#
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
BUILD="${1:-$REPO_ROOT/build}"

# names declared with the mark in a header
marked() {
    sed -n "s/^$2 .*[^A-Za-z0-9_]\\([A-Za-z_][A-Za-z0-9_]*\\) *(.*/\\1/p" "$1" | sort -u
}

# names of the functions and data a shared library exports
exported() {
    if [ "$(uname)" = "Darwin" ]; then
        # macOS prefixes every C symbol with '_'
        nm -gU "$1" | awk '{print $3}' | sed 's/^_//'
    else
        # _init, _fini, _edata... come from the toolchain, not from the sources
        nm -D --defined-only "$1" | awk '$2 ~ /^[TDBR]$/ {print $3}' |
            grep -vE '^(_init|_fini|_edata|_end|__bss_start)$'
    fi | sort -u
}

# $1 = library name, $2 = its source directory
find_lib() {
    local dir f
    for dir in "$BUILD/$2" "$BUILD/$2/.libs"; do
        for f in "$dir/lib$1.so" "$dir/lib$1.dylib"; do
            if [ -e "$f" ]; then
                echo "$f"
                return 0
            fi
        done
    done
    return 0
}

status=0
for spec in "bufrdeco:src/bufrdeco:bufrdeco.h:BUFRDECO_API" "bufr2tac:src/libraries:bufr2tac.h:BUFR2TAC_API"; do
    IFS=: read -r lib dir header mark <<<"$spec"
    header="$dir/$header"
    so="$(find_lib "$lib" "$dir")"
    if [ -z "$so" ]; then
        echo "exports: cannot find the shared lib$lib in $BUILD; build the project first" >&2
        exit 2
    fi
    want="$(marked "$REPO_ROOT/$header" "$mark")"
    have="$(exported "$so")"
    missing="$(comm -23 <(echo "$want") <(echo "$have"))"
    extra="$(comm -13 <(echo "$want") <(echo "$have"))"
    if [ -n "$missing$extra" ]; then
        status=1
        [ -n "$missing" ] && echo "FAIL lib$lib: marked in $header but not exported:" $missing
        [ -n "$extra" ] && echo "FAIL lib$lib: exported but not marked with $mark:" $extra
    else
        echo "PASS lib$lib exports the $(echo "$want" | wc -l | tr -d ' ') functions of its API"
    fi
done
exit $status
