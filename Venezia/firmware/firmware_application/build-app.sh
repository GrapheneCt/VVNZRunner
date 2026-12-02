#!/bin/bash
#
# Build the Venezia firmware application and link the final image from the
# core libraries in build/core.  Invoked by build_application.bat.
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
# Relative so workspace paths containing spaces work (make runs in APP_DIR).
LIBGCC="../toolchain/mep/lib/gcc/mep-elf/$(mep-elf-gcc -dumpversion)/el/libgcc.a"

echo "== Venezia application build =="
echo "compiler : $(mep-elf-gcc --version | head -1)"
echo "linker   : $(mep-elf-ld --version | head -1)"
echo "jobs     : $JOBS"
echo

exec make -C "$APP_DIR" -j"$JOBS" \
    GCC=mep-elf- \
    BINUTILS=mep-elf- \
    LIBGCC="$LIBGCC" \
    SHELL=/usr/bin/bash \
    "$@"
