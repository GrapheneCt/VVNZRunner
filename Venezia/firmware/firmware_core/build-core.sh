#!/bin/bash
#
# Build the Venezia firmware core (kernel, drivers, runtime) into the static
# libraries under build/core.  Invoked by build_core.bat.
#
set -e

PATH="/usr/bin:$PATH"
export PATH

APP_DIR="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$APP_DIR/.." && pwd)"

export PATH="$ROOT/toolchain/mep/bin:$PATH"
export TMPDIR="$ROOT/toolchain/tmp"
export TMP="$(cygpath -m "$TMPDIR")"
export TEMP="$TMP"
mkdir -p "$TMPDIR"

JOBS="${JOBS:-$(nproc 2>/dev/null || echo 4)}"

echo "== Venezia core build =="
echo "compiler : $(mep-elf-gcc --version | head -1)"
echo "jobs     : $JOBS"
echo

exec make -C "$APP_DIR" -j"$JOBS" \
    GCC=mep-elf- \
    BINUTILS=mep-elf- \
    SHELL=/usr/bin/bash \
    "$@"
