#!/bin/bash
# Build GCC 4.5.4 for target mep-elf, host x86_64-w64-mingw32.
# Produces mep-elf-gcc + target libgcc (all MeP multilibs, including "el").
set -e
export PATH=/usr/bin:/cygdrive/c/MinGW/bin
HOST=x86_64-w64-mingw32
WS=/cygdrive/c/Users/user/Desktop/venezia/vnzimg/firmware
PREFIX_WIN="C:/Users/user/Desktop/venezia/vnzimg/firmware/toolchain/mep"
SRC=$WS/toolchain/src
DEPS_WIN="C:/Users/user/Desktop/venezia/vnzimg/firmware/toolchain/host"
export PATH="/cygdrive/c/Users/user/Desktop/venezia/vnzimg/firmware/toolchain/mep/bin:$PATH"
export CC=/cygdrive/c/MinGW/bin/gcc
export CXX=/cygdrive/c/MinGW/bin/g++
export CFLAGS="-O2 -std=gnu89 -fcommon"
export CXXFLAGS="-O2 -std=gnu++98 -fpermissive"
export LDFLAGS="-static-libgcc"
export TMP="C:/Users/user/Desktop/venezia/vnzimg/firmware/toolchain/tmp"
export TEMP="$TMP"
export TMPDIR="$WS/toolchain/tmp"
mkdir -p "$TMPDIR"

cd "$SRC/gcc-4.5.4"
rm -rf mep-elf config.cache host-x86_64-w64-mingw32/gcc/config.cache 2>/dev/null || true

./configure --target=mep-elf --host="$HOST" --build="$HOST" --prefix="$PREFIX_WIN" \
    --enable-languages=c --disable-nls --disable-shared --enable-static \
    --disable-bootstrap --disable-werror \
    --disable-libssp --disable-libgomp --disable-libmudflap --disable-libquadmath \
    --without-headers --with-newlib \
    --with-gmp="$DEPS_WIN" --with-mpfr="$DEPS_WIN" --with-mpc="$DEPS_WIN"

echo "===== all-gcc ====="
make -j8 all-gcc MAKEINFO=true
echo "===== all-target-libgcc ====="
make -j8 all-target-libgcc MAKEINFO=true host_subdir=host-x86_64-w64-mingw32
echo "===== install ====="
make install-gcc MAKEINFO=true
make install-target-libgcc MAKEINFO=true host_subdir=host-x86_64-w64-mingw32
echo "GCC OK"
"$PREFIX_WIN/bin/mep-elf-gcc.exe" --version | head -1
"$PREFIX_WIN/bin/mep-elf-gcc.exe" -print-multi-lib
