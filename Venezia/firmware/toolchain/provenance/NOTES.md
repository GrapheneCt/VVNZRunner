# Toolchain rebuild notes

These are the build steps and patches used to produce `toolchain/mep`
(GCC 4.5.4 + binutils 2.27 for mep-elf).  They are kept for reproducibility;
they are not needed to build the firmware.

## Sources

| Package  | Version | URL |
|----------|---------|-----|
| GCC      | 4.5.4   | http://ftp.gnu.org/gnu/gcc/gcc-4.5.4/gcc-4.5.4.tar.bz2 |
| binutils | 2.27    | http://ftp.gnu.org/gnu/binutils/binutils-2.27.tar.bz2 |
| GMP      | 5.0.5   | http://ftp.gnu.org/gnu/gmp/gmp-5.0.5.tar.bz2 |
| MPFR     | 2.4.2   | http://ftp.gnu.org/gnu/mpfr/mpfr-2.4.2.tar.bz2 |
| MPC      | 1.0.2   | http://ftp.gnu.org/gnu/mpc/mpc-1.0.2.tar.gz |

Host: `x86_64-w64-mingw32` (native MinGW-w64, *not* MSYS/Cygwin), GCC 12.2.
Target: `mep-elf`.  Install prefix: `toolchain/mep` (relocatable).

## Why binutils had to be rebuilt natively

The firmware's sources reference data with negative offsets (`array-1`,
`array-1260`).  For 24/12-bit MeP addressing the assembler encodes such an
expression as a *complex symbol* whose name mangles the expression, e.g.
`+:s24:at9UnitCoefficientCounts:#ffffffff`.  The linker evaluates it in
`bfd_vma`, which is `unsigned long`:

* MSYS/Cygwin-hosted binutils (LP64): `long` is 64-bit, `#ffffffff` parses as
  +4294967295, `symbol + 4294967295` no longer fits 24 bits and the link dies
  with `relocation truncated to fit: R_MEP_UIMM24`.
* Native MinGW binutils (LLP64): `long` is 32-bit, the addition wraps modulo
  2^32, giving `symbol-1` as intended.

A 32-bit `bfd_vma` is what a 2010-era Windows toolchain had, which is why the
original firmware sources never needed (and never mention) any workaround.
The bundled binutils are therefore built from pristine 2.27 sources with the
native MinGW host compiler.

## GCC 4.5.4 patches

1. `libiberty/strerror.c` — modern mingw-w64 headers declare `sys_errlist`
   themselves, so the old `extern` declarations conflict.  Insert before the
   first `#ifndef HAVE_SYS_ERRLIST`:

   ```c
   #if defined (__MINGW32__) || defined (_WIN32)
   #undef HAVE_SYS_ERRLIST
   #endif
   ```

2. Documentation is skipped with `MAKEINFO=true` (modern texinfo rejects the
   2010-era `.texi` files).

3. `mep-elf/libgcc/Makefile` after configuration: `gcc_objdir` uses
   `$(host_subdir)`, which is empty when the top-level make drives the target
   sub-make, so point it at the host build tree explicitly:

   ```
   gcc_objdir = $(MULTIBUILDTOP)../../host-x86_64-w64-mingw32/gcc
   ```

   and add the freestanding define the `--without-headers` configuration needs:

   ```
   CFLAGS = -g -O2 -std=gnu89 -fcommon -Dinhibit_libc
   ```

4. Host tools are built with `-std=gnu89` (C) / `-std=gnu++98` (C++) and
   `-fcommon`, since the sources predate modern compiler defaults.

## Build order

1. `build-deps.sh`      GMP, MPFR, MPC (static, MinGW host)
2. `build-binutils.sh`  binutils 2.27 (native host, mep-elf target)
3. `build-gcc.sh`       GCC 4.5.4 configure + `all-gcc` + install-gcc
4. `build-libgcc.sh`    target libgcc for every MeP multilib (el, allopt, far)

The scripts contain the absolute paths used on the build machine; adjust the
`WS`/`PREFIX` variables to rebuild elsewhere.
