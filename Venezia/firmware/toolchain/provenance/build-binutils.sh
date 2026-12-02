#!/bin/bash
# Build binutils 2.27 for target mep-elf, host x86_64-w64-mingw32.
#
# The build is deliberately *native* (MinGW, LLP64: long is 32-bit), not
# MSYS/Cygwin-hosted (LP64).  This matters for MeP complex relocations:
# bfd_vma is `unsigned long`, and the linker evaluates expressions like
# "symbol-1" from the mangled complex-symbol name.  With a 64-bit bfd_vma,
# "#ffffffff" is read as +4294967295 instead of -1 and the link fails with
# "relocation truncated to fit: R_MEP_UIMM24".  A native 32-bit-long build
# reproduces the behaviour of the original vendor toolchain.
set -e
export PATH=/usr/bin:/cygdrive/c/MinGW/bin
HOST=x86_64-w64-mingw32
WS=/cygdrive/c/Users/user/Desktop/venezia/vnzimg/firmware
PREFIX="C:/Users/user/Desktop/venezia/vnzimg/firmware/toolchain/mep"
SRC=$WS/toolchain/src
export CC=/cygdrive/c/MinGW/bin/gcc
export CXX=/cygdrive/c/MinGW/bin/g++
export CFLAGS="-O2 -std=gnu89 -fcommon"
export CXXFLAGS="-O2 -std=gnu++98"
export TMP="$PREFIX/../tmp"
export TEMP="$TMP"
export TMPDIR="$WS/toolchain/tmp"
mkdir -p "$TMPDIR"

cd "$SRC/binutils-2.27"
./configure --target=mep-elf --host="$HOST" --build="$HOST" --prefix="$PREFIX" \
    --disable-nls --disable-werror --disable-shared --enable-static

# Build only what the cross toolchain needs, plus the host binutils.
make -C libiberty -j8
make -C bfd       -j8
make -C opcodes   -j8
make -C gas       -j8      # as-new.exe
make -C ld        -j8      # ld-new.exe
# libtool puts the plain libiberty archive before libbfd; a second libiberty
# at the end of the command line restores static link order.
make -C binutils  -j8 MAKEINFO=true LIBS="../libiberty/libiberty.a -ldl"

make -C bfd install
make -C opcodes install
make -C gas install
make -C ld install
make -C binutils install MAKEINFO=true LIBS="../libiberty/libiberty.a -ldl"
echo "BINUTILS OK"
"$PREFIX/bin/mep-elf-as.exe" --version | head -1
"$PREFIX/bin/mep-elf-ld.exe" --version | head -1
