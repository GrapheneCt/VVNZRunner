#!/bin/bash
# Build host dependencies for the MeP cross toolchain (MinGW-w64 native host).
set -e
export PATH=/usr/bin:/c/MinGW/bin
HOST=x86_64-w64-mingw32
WS=/c/Users/user/Desktop/venezia/vnzimg/firmware
SRC=$WS/toolchain/src
PREFIX=$WS/toolchain/host
export CC=/c/MinGW/bin/gcc
export CXX=/c/MinGW/bin/g++
export CFLAGS="-O2 -std=gnu89"
export CXXFLAGS="-O2 -std=gnu++98"
mkdir -p "$PREFIX"

build() {
  local name=$1 dir=$2; shift 2
  echo "===== $name ====="
  cd "$SRC/$dir"
  ./configure --prefix="$PREFIX" --host="$HOST" --build="$HOST" \
      --disable-shared --enable-static "$@"
  make -j8
  make install
  echo "===== $name done ====="
}

build gmp    gmp-5.0.5  --disable-cxx
build mpfr   mpfr-2.4.2 --with-gmp="$PREFIX"
build mpc    mpc-1.0.2  --with-gmp="$PREFIX" --with-mpfr="$PREFIX"
echo "DEPS OK"
