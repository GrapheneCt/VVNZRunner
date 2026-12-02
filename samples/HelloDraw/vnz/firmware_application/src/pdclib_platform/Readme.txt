PDCLib platform port -- HelloDraw sample firmware
=================================================

This directory is the PDCLib "platform overlay" for the Venezia firmware
(Toshiba MeP c5 + IVC2, freestanding).  Upstream PDCLib lives in ../pdclib;
the generic library is built from ../pdclib/functions, while this overlay
provides the platform-specific configuration and glue.

Files
-----

  include/pdclib/_PDCLIB_config.h        concrete config (upstream's is a CMake
                                         template with @...@ placeholders)
  include/pdclib/_PDCLIB_platform_*.h    platform errno/fcntl (empty: no host)
  include/pdclib/_PDCLIB_defguard.h      no host headers to guard
  include/float.h, signal.h, threads.h   platform headers
  include/uart.h                         UART0 console driver interface
  functions/...                          OS glue and stubs (see below)
  functions/vnz/uart.c                   UART0 console driver (TX + RX)

Build
-----

firmware_application/Makefile compiles

  ../pdclib/functions/**/*.c   minus _dlmalloc/malloc.c and stdio/remove.c
  pdclib_platform/functions/**/*.c

into build/libpdclib.a, which is linked after the application objects and
before libgcc.  The application compiles against the PDCLib headers first, so
<stdint.h>, <stdio.h>, <stdlib.h>, <string.h> etc. come from PDCLib.

Compiler compatibility (GCC 4.5.4 for MeP)
------------------------------------------

GCC 4.5 predates the __INT*_TYPE__ / __INT_LEAST*__ / __INT_FAST*__ macros,
the C11 __*_DECIMAL_DIG__ macros, __BYTE_ORDER__ and the integer constant
suffix macros.  _PDCLIB_config.h supplies all of them for this target
(ILP32, two's complement, little-endian).  Varargs use __builtin_va_list
(the __mep__ branch in the config).  C11 keywords are avoided by PDCLib's
C99 path.  C11 threads are disabled by __STDC_NO_THREADS__.

Linking notes
-------------

firmware_core/libutil.a is NOT linked into this application:
* PDCLib provides the C string functions (memcpy/memmove/memset/abs are also
    in firmware_core/lib/string.c), and
* firmware_core/lib/softfloat.c only implements a subset of the float
    runtime and collides with libgcc's objects (duplicate __adddf3 as soon as
    PDCLib's floating-point printf pulls __subdf3 from libgcc).
libgcc supplies the float and 64-bit integer helpers here.  image.ld discards
.eh_frame/.gcc_except_table (freestanding, no unwinding).

Console (UART0)
---------------

stdin, stdout and stderr are wired to UART0 (the Vita debug console):

* uart_console_init() initialises the port once on first stream use
    (uart_init(): 115200 baud, from functions/vnz/uart.c).
* _PDCLIB_flushbuffer() sends the stream buffer out of the UART write FIFO,
    translating '\n' to CR LF.
* _PDCLIB_fillbuffer() blocks until at least one character is in the UART
    read FIFO, then takes whatever else is already waiting.  CR and CR LF are
    normalised to the single '\n' the text stream expects.
* stdout is line-buffered (flushed on '\n', when the 1 KiB buffer fills, on
    fflush(stdout), or at exit); stderr is unbuffered; stdin is line-buffered
    and blocks on read.

The register usage follows the Henkaku wiki "UART Registers" page
(https://wiki.henkaku.xyz/index.php?title=UART_Registers):
  0x28  status (bit 8: write FIFO not full, bit 9: port ready)
  0x54  ack, 0x77F written after the read FIFO has been drained
  0x68  read FIFO words available (bits 0-5)
  0x70  write FIFO
  0x78  read FIFO (the character is assumed to be the low byte)

Caveats: UART0 is shared with the ARM, cMep and Syscon debug consoles; reading
stdin consumes bytes that the other side might otherwise see, and all writers
interleave on the same wire.  uart_init() waits for the port-ready status bit,
so it will block if UART0's clock/power is not enabled.

Runtime baud rate
-----------------

  unsigned int uart_set_baudrate( int bus, unsigned int baud );
  unsigned int uart_console_set_baudrate( unsigned int baud );

uart_set_baudrate() reprograms the port's clock generator at runtime.  It
evaluates both input clocks (3 MHz and 12 MHz), computes the integer prescaler
for each, and programs the setting with the smallest error (a tie prefers
3 MHz).  It writes bits 17:16 = clock selector and bits 15:0 = prescaler, and
returns the baud rate actually generated, or 0 when the rate cannot be
represented (a prescaler of 0 would stop the port, so those requests are
rejected).  Examples, matching the Henkaku register table:

      300 -> 0x012710      115200 -> 0x01001A      460800 -> 0x02001A
     4800 -> 0x010271      250000 -> 0x01000C      921600 -> 0x02000D
     9600 -> 0x0204E2      230400 -> 0x01000D     3000000 -> 0x010001

The default remains 115200: uart_init() still programs 0x1001A and the console
only changes rate when uart_console_set_baudrate() is called.  That helper
initialises UART0 if necessary, flushes stdout/stderr at the old rate, and then
reprograms the port.

Do not change the rate while a character is in flight (it would be corrupted);
uart_console_set_baudrate() handles this by flushing first.  For other buses,
make sure the port is idle before calling uart_set_baudrate().  The far end of
the link must switch to the new rate as well.

Platform functions (all stubs unless noted)
-------------------------------------------

  _PDCLIB_Exit(status)          halt in an endless loop (no process to exit)
  _PDCLIB_open(...)             _PDCLIB_NOHANDLE (no file system)
  _PDCLIB_close(fd)             0
  _PDCLIB_fillbuffer(stream)    UART0 receive (see Console above)
  _PDCLIB_flushbuffer(stream)   UART0 transmit (see Console above)
  _PDCLIB_seek(...)             -1
  _PDCLIB_changemode(...)       INT_MIN (unsupported; freopen() closes + fails)
  _PDCLIB_realpath(path)        NULL
  _PDCLIB_remove(path)          -1
  _PDCLIB_rename(old, new)      -1
  remove(path)                  -1 (overrides PDCLib's POSIX/unlink version)
  tmpfile()                     NULL
  getenv(name)                  NULL
  getenv_s(...)                 0, empty result
  system(cmd)                   -1 (no command processor)
  time(t)                       0 / (time_t)-1 (no RTC)
  clock()                       (clock_t)-1
  timespec_get(...)             0
  signal() / raise()            PDCLib's example implementation (handlers are
                                kept in memory; no real OS signals)

String-based formatting (snprintf/sprintf/vsnprintf) and scanning (sscanf)
work without a device; printf/fprintf/fputs/fgets/getchar go to/from UART0.

Allocation (caller-provided heap)
---------------------------------

PDCLib's standard allocation functions are implemented in
functions/stdlib/alloc.c on top of a kernel pool heap that the application
creates over memory it owns:

  std_heap_create(base, size)   create the heap over a Venezia physical range
  std_heap_delete()             delete it (allocations must be gone first)
  (see pdclib_platform/include/heap.h)

base/size are a physical range that must be public-window convertible
(0x18000000-0x28000000 or 0x40000000-0x50000000), must not overlap the
kernel's existing heaps, and must stay valid for the heap's whole lifetime.
vnzHeapCreatePool() makes the kernel pool heap; the functions here then take
blocks from it with vnzHeapAllocatePublic()/vnzHeapFreePublic(), so the
pointers malloc() returns are public-window addresses (usable from other
cores through the shared L2 window).

Each allocation carries a 16-byte header in front of the pointer returned to
the caller (at the block start for malloc; at an aligned position inside the
block for aligned_alloc).  The header stores the kernel block pointer, its
size, and the requested size (used by realloc).  Blocks are 0x40-aligned and
the header is 16 bytes, so malloc() returns 16-byte aligned pointers; sizes
are rounded up to 0x40 by the kernel pool.

There is no fallback.  Before std_heap_create() has succeeded (and after
std_heap_delete()) the standard functions fail: malloc/calloc/realloc/
aligned_alloc return NULL and free is a no-op.  Exhausting the heap also
returns NULL.

  calloc        multiplies with overflow checking and zeroes the result
  realloc       alloc/copy/free (NULL acts as malloc, size 0 frees and
                returns NULL); the old block is kept if the copy fails
  aligned_alloc any power-of-two alignment (over-allocates and pads); the
                prototype is in <alloc.h>, because PDCLib's <stdlib.h> has
                none

The functions are thread-safe within the kernel pool's locking, but the heap
pointer itself is a cached .application global: allocation is meant to be
used from the application core (e.g. RPC server threads), not from VThread
worker cores without further synchronisation.

PDCLib call sites that allocate, and now work when the heap has room:
  streams:  stdio/fopen.c (2), stdio/freopen.c (12), stdio/fclose.c (4),
            stdio/setvbuf.c (6), _PDCLIB/_PDCLIB_init_file_t.c (5)
  locale:   locale/setlocale.c (11 frees), _PDCLIB_load_lc_collate.c (3),
            _PDCLIB_load_lc_ctype.c (8), _PDCLIB_load_lc_messages.c (4),
            _PDCLIB_load_lc_monetary.c (6), _PDCLIB_load_lc_numeric.c (4),
            _PDCLIB_load_lc_time.c (4), _PDCLIB_load_lines.c (1)

The *printf/*scanf back ends are stack-based and do not allocate.  The static
stdin/stdout/stderr streams and their 1 KiB buffers work without malloc.
Known limitations / TODO
------------------------

* the allocator has no built-in heap: std_heap_create() must be called with a
  memory range the application owns before malloc/calloc/realloc/free work
  (there is no fallback, and the heap must outlive its allocations)
* no file system, no environment, no command processor
* no real time source
* locale loading from files cannot work; the "C" locale is built in
* C11 threads not provided (__STDC_NO_THREADS__)
* UART0 is a shared debug console (see Console caveats)
