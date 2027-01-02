#!/usr/bin/env bash
#
# Checks the files that bufrnoaa -f writes, from an archive made here: the BUFR with the same header
# get different names, and a wrong header does not stop the next ones. tests/regression/ only
# compares what bufrnoaa prints.
#
# usage: tests/check_bufrnoaa.sh [build_dir]
#   build_dir: where bufrnoaa was built (default: build)
#
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="$(cd "${1:-$REPO_ROOT/build}" && pwd)"
IN="$REPO_ROOT/tests/regression/inputs"
A="$IN/20261204001138_IOBD23_LIIB_040005.bufr"
B="$IN/20261204001129_IOBC00_RJTD_040000_BBB_8990.bufr"
C="$IN/20261204000630_IOBB00_KWBC_040005_BBB_25e1.bufr"
DIR="$(mktemp -d)"
trap 'rm -rf "$DIR"' EXIT
cd "$DIR"

# $1 = header, $2 = BUFR file
bulletin() {
    printf '****%010d****\n%s\r\r\n' $(($(wc -c <"$2") + ${#1} + 7)) "$1"
    cat "$2"
    printf '\r\r\n'
}

# the archive has the time of the last second of a year
{
    bulletin "IOBF08 KWNB 311940 RRX" "$A"
    bulletin "IOBF08 KWNB 311940 RRX" "$B"
    bulletin "IOBF08 KWNB 311940 RRX" "$A"
    bulletin "IOBF08/KWNB 311940" "$A"
    bulletin "IOBF08 KWNB 311940 RRX" "$C"
    bulletin "IOBF08 KWNB 311940" "$B"
} >in.bin
TZ=UTC touch -t 202612312359.59 in.bin

cat >expected <<END
20261231235959_IOBF08_KWNB_311940.bufr
20261231235959_IOBF08_KWNB_311940_RRX.bufr
20270101000000_IOBF08_KWNB_311940.bufr
20270101000000_IOBF08_KWNB_311940_RRX.bufr
20270101000001_IOBF08_KWNB_311940_RRX.bufr
END

# twice: the files of another run are written again with the same names
for run in 1 2; do
    "$BUILD/src/apps/bufrnoaa" -i in.bin -T O -f -q
    for f in *.bufr; do echo "$f"; done | LC_ALL=C sort | diff expected -
    cmp "$A" 20261231235959_IOBF08_KWNB_311940_RRX.bufr
    cmp "$B" 20270101000000_IOBF08_KWNB_311940_RRX.bufr
    cmp "$C" 20270101000001_IOBF08_KWNB_311940_RRX.bufr
    cmp "$A" 20261231235959_IOBF08_KWNB_311940.bufr
    cmp "$B" 20270101000000_IOBF08_KWNB_311940.bufr
done
echo "bufrnoaa: files OK"
