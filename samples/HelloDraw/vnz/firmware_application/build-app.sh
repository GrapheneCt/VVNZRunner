#!/bin/bash
#
# Build the HelloDraw sample firmware application and link the image from the
# core libraries in build/core.  Invoked by build_firmware.bat.
#
set -e

PATH="/usr/bin:$PATH"
export PATH

APP_DIR="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$APP_DIR/.." && pwd)"

# The MeP toolchain is shared with the main firmware tree; build_firmware.bat
# points TOOLCHAIN_DIR at it.
TOOLCHAIN_DIR="${TOOLCHAIN_DIR:-$ROOT/toolchain}"
TOOLCHAIN_DIR="$(cygpath -u "$TOOLCHAIN_DIR")"
if [ ! -x "$TOOLCHAIN_DIR/mep/bin/mep-elf-gcc.exe" ] && [ ! -x "$TOOLCHAIN_DIR/mep/bin/mep-elf-gcc" ]; then
	echo "ERROR: MeP toolchain not found under: $TOOLCHAIN_DIR"
	echo "       set TOOLCHAIN_DIR to the bundled toolchain directory."
	exit 1
fi

export PATH="$TOOLCHAIN_DIR/mep/bin:$PATH"
export TMPDIR="$TOOLCHAIN_DIR/tmp"
export TMP="$(cygpath -m "$TMPDIR")"
export TEMP="$TMP"
mkdir -p "$TMPDIR"

JOBS="${JOBS:-$(nproc 2>/dev/null || echo 4)}"

echo "== HelloDraw firmware application build =="
echo "compiler : $(mep-elf-gcc --version | head -1)"
echo "linker   : $(mep-elf-ld --version | head -1)"
echo "jobs     : $JOBS"
echo

exec make -C "$APP_DIR" -j"$JOBS" \
    GCC=mep-elf- \
    BINUTILS=mep-elf- \
    SHELL=/usr/bin/bash \
    "$@"
