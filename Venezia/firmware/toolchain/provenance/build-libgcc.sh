#!/bin/bash
set -e
export PATH=/usr/bin:/cygdrive/c/MinGW/bin
WS=/cygdrive/c/Users/user/Desktop/venezia/vnzimg/firmware
PREFIX_WIN="C:/Users/user/Desktop/venezia/vnzimg/firmware/toolchain/mep"
SRC=$WS/toolchain/src
export PATH="$WS/toolchain/mep/bin:$PATH"
export CC=/cygdrive/c/MinGW/bin/gcc
export CXX=/cygdrive/c/MinGW/bin/g++
export CFLAGS="-O2 -std=gnu89 -fcommon"
export CXXFLAGS="-O2 -std=gnu++98 -fpermissive"
export LDFLAGS="-static-libgcc"
export TMP="C:/Users/user/Desktop/venezia/vnzimg/firmware/toolchain/tmp"
export TEMP="$TMP"
export TMPDIR="$WS/toolchain/tmp"
mkdir -p "$TMPDIR"

cd "$SRC/gcc-4.5.4/mep-elf/libgcc"
sed -i 's/^CFLAGS = .*/CFLAGS = -g -O2 -std=gnu89 -fcommon -Dinhibit_libc/' Makefile
make -j8 host_subdir=host-x86_64-w64-mingw32
make host_subdir=host-x86_64-w64-mingw32 install
echo "LIBGCC OK"
ls -d "$PREFIX_WIN/lib/gcc/mep-elf/4.5.4"/*/ 2>/dev/null | head
