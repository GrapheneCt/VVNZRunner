# HelloDraw

HelloDraw is a minimal end-to-end demonstration of VVNZRunner:

- the **ARM side** is a PS Vita userland application that injects a custom
  Venezia firmware image, calls three sample RPCs and displays a framebuffer;
- the **Venezia side** is a small MeP firmware application that serves those
  RPCs on its kernel threads and VThreads;
- the firmware application uses a **PDCLib port** so normal C code
  (`printf`, `malloc`, standard headers) works on the MeP cores.

The ARM application is built with the Vita SDK. The firmware image is built
with the MeP toolchain bundled with the main Venezia firmware tree.

## Layout

```text
samples/HelloDraw/
  main.c, util.c, util.h, shared.h   ARM application and shared RPC structs
  HelloDraw.vcxproj                  ARM Visual Studio project
  vnz/
    build_firmware.bat               builds the MeP image
    firmware_core/                   shared kernel/drivers source tree
    firmware_application/            HelloDraw MeP application
      image.ld, Makefile
      src/
        main.c                       kernel-thread/RPC framework
        sample_main.c                the three sample RPC handlers
        sample_main.h
        application.h, cache.c, memory.c, vnzlib.c
        sce_font.h                   8x16 bitmap font used by the render job
        pdclib/                      vendored upstream PDCLib
        pdclib_platform/             MeP/Venezia port of PDCLib
    build/vnzimg.bin                 output image
```

## ARM side

The ARM application owns the image file and the memory that Venezia uses, and
decides what gets rendered. It performs this sequence:

1. `vnzBridgeInit("app0:vnzimg.bin")` injects the image built by
   `vnz/build_firmware.bat` and cold boots it. The file must be next to the
   application (the HelloDraw project copies `vnz\build\vnzimg.bin` to its
   output directory).
2. Calls **RPC 1** (`VNZ_RPC_PRINTF_TEST`): the Venezia side prints to UART0
   and reports its current stack size/usage.
3. Demonstrates a memory handoff for **RPC 2** (`VNZ_RPC_HEAP_TEST`):
   - allocates a 1 MiB + 1 MiB-alignment `SceKernelAllocMemBlock` of
     phycont non-cached main memory;
   - opens it as a codec-engine unmapped memblock;
   - allocates 1 MiB from it, registers the allocation, and converts the
     user VA to a Venezia physical address;
   - passes that paddr and size to the firmware, which creates a PDCLib heap
     over it, calls `malloc`/`free`, and deletes the heap.
4. Allocates two CDRAM framebuffers (`960x544x4`), maps them to Venezia with
   `vnzBridgeMapMemory(..., writable = 1)`, and passes their physical
   addresses in a `VnzRenderArg` through SPRAM mode.
5. Calls **RPC 3** (`VNZ_RPC_RENDER`) once and then in a loop:
   - `sceCtrlPeekBufferPositive` fills `arg.ctrl[0]` (DPAD and X are used by
     the firmware render job);
   - `vnzBridgeExec` runs the render job on Venezia;
   - `sceDisplaySetFrameBuf` presents `s_fbMemory[arg.fbidx]`;
   - waits for the next VSync.
6. Unmaps/frees the framebuffers and calls `vnzBridgeTerm()`, which restores
   the pristine Venezia firmware.

The ARM side uses the Vita SDK C library; PDCLib is used only on the MeP side.

Controls: **DPAD** moves the text, **X** turns its background red.

## Venezia side

The image contains the normal VVNZRunner kernel and drivers plus a
HelloDraw-specific application. The application framework is the same one used
by the clean Venezia firmware:

- ten kernel threads are created on the application core:
  - eight RPC server threads, one per SPRAM slot 0-7;
  - one system-server thread for slot 8;
  - one interrupt/doorbell thread (priority 8);
- the interrupt thread creates the 2 MiB HEAP pool from
  `VNZ_KERNEL_MEMORY_HEAP`, starts the servers and forwards doorbells;
- the ARM writes an RPC slot in SPRAM and rings the corresponding doorbell;
  the matching server executes the handler and rings back with the result;
- item 0 of `g_rpcFunctions` is the unsupported placeholder; only entries 1-3
  are implemented by HelloDraw.

| RPC | Handler | What it does |
|---|---|---|
| 1 | `rpcVeneziaPrintfTest` | Prints `Hello world from Venezia!` and the current stack size/usage to UART0. |
| 2 | `rpcVeneziaHeapTest` | Creates a PDCLib heap over the ARM-provided physical range, calls `malloc(size - 256)` and `free`, then deletes the heap. |
| 3 | `rpcVeneziaRender` | Reads the `VnzRenderArg` from the SPRAM exec payload, opens the framebuffer/argument memory through the memory protocol, and runs `renderJob` on a VThread worker. |

The render path is a small VThread demonstration:

- the handler opens the ARM-published argument descriptor at
  `SPRAM + 0xE00` (`0xF1840E00` uncached);
- it opens the argument and framebuffer physical ranges as public/private
  memory for the MeP cores;
- it creates a VThread context on the RPC 503 resource and submits
  `renderJob`; the job runs on a worker core, clears the framebuffer, draws
  the 8x16 font text and applies the DPAD/X input;
- the handler waits for the job's `DONE_FLAG` before returning, so the RPC
  result means the frame was written.

The sample creates only the HEAP pool (the WORK/CDRAM pool creation is
commented out). Its stack sizes are **0x1000** for the server/system/interrupt
threads because PDCLib's `printf` path needs more stack than the production
Venezia application (`0x400`).

## How this image differs from `firmware_application_clean`

Both applications are media-less: no AVC/JPEG/audio codecs are linked, and
every unused RPC entry points at `rpcUnsupported`. HelloDraw is otherwise not
the same application:

| | `firmware_application_clean` | HelloDraw |
|---|---|---|
| Media codecs | none | none |
| RPC 1-3 | `rpcUnsupported` | printf, heap and render demos |
| C library | firmware_core's minimal string code (`libutil.a`) | vendored **PDCLib** + platform port |
| `libutil.a` linked | yes | no (PDCLib supplies string functions; libgcc supplies float/64-bit helpers) |
| Sample sources | none | `sample_main.c`, `sce_font.h`, extra RPC/table code |
| Server thread stacks | `0x400` | `0x1000` |
| `.application` size | 14,904 B | 74,076 B |
| Final image size | 84,536 B | 143,708 B |
| Image variant | `build/clean/vnzimg.bin` | `build/vnzimg.bin` |

The roughly 59 KB (59,172 bytes) size difference is almost entirely
`.application` and comes from PDCLib (locale tables, formatted-output code,
stdio buffers, and the libgcc floating-point helpers it pulls in) plus the
sample font and RPC code. The kernel, drivers and the compact image layout are
the same.

## PDCLib port

The port is documented in detail in
[`pdclib_platform/Readme.txt`](vnz/firmware_application/src/pdclib_platform/Readme.txt).
The important points are:

### Integration

- Upstream PDCLib is vendored under `src/pdclib`; the MeP/Venezia-specific
  configuration, headers and OS glue live in `src/pdclib_platform`.
- `firmware_application/Makefile` compiles both into `build/libpdclib.a`.
  It deliberately excludes PDCLib's `_dlmalloc/malloc.c` (allocation is
  provided by the port) and the generic POSIX `stdio/remove.c`.
- The application includes PDCLib headers first, so `<stdio.h>`, `<stdlib.h>`,
  `<string.h>`, `<stdint.h>`, etc. are PDCLib's versions.
- firmware_core's `libutil.a` is **not** linked: PDCLib provides the string
  functions, and core's partial soft-float collides with libgcc's float
  helpers.

### GCC 4.5 / MeP compatibility

GCC 4.5 for MeP predates several predefined C11/C99 macros. The port's
`_PDCLIB_config.h` supplies the missing integer-type, byte-order, decimal-digit
and integer-constant-suffix definitions for the target (ILP32, two's
complement, little-endian), uses `__builtin_va_list` for varargs and disables
C11 threads with `__STDC_NO_THREADS__`.

### Allocation

PDCLib's standard `malloc`/`calloc`/`realloc`/`free`/`aligned_alloc` are
implemented over a **caller-provided kernel pool heap**:

- `std_heap_create(base, size)` creates the heap over a Venezia physical range
  that the application owns;
- the range must be public-window convertible and must not overlap the
  kernel's existing heaps;
- allocations come from `vnzHeapCreatePool()` via
  `vnzHeapAllocatePublic()`/`vnzHeapFreePublic()`, so returned pointers are
  public-window addresses usable through the shared L2;
- each allocation has a 16-byte header; blocks are `0x40`-aligned, so
  `malloc` returns 16-byte-aligned pointers;
- there is no fallback: before `std_heap_create()` or after
  `std_heap_delete()`, allocation returns NULL. The heap pointer is a cached
  `.application` global, so allocation is intended for the application/RPC
  server cores rather than unsynchronised VThread workers.

RPC 2 exercises this path with a range supplied by the ARM side.

### Console: stdout, stdin and stderr on UART0

PDCLib's streams are routed to the Vita's **UART0 debug console**, not to a
file system or the ARM console:

- `uart_console_init()` initialises UART0 once on first stream use:
  115200 baud, from `pdclib_platform/functions/vnz/uart.c`;
- `_PDCLIB_flushbuffer()` writes stdout/stderr bytes through the UART TX FIFO
  and converts `\n` to CR LF;
- `_PDCLIB_fillbuffer()` blocks for stdin until at least one character is in
  the RX FIFO, then drains what is already waiting; CR and CR LF are normalised
  to a single `\n`;
- stdout is line-buffered (flushed on `\n`, full 1 KiB buffer,
  `fflush(stdout)`, or exit); stderr is unbuffered; stdin is line-buffered.

`uart_console_set_baudrate()` flushes stdout/stderr at the old rate and then
reprograms UART0; `uart_console_set_baudrate(9600)` is present in
`rpcVeneziaPrintfTest` as a commented example.

### Other platform glue

The port provides stubs for a platform without a file system, environment,
command processor or RTC: `_PDCLIB_open` returns no handle, `getenv` returns
NULL, `system` fails, `time`/`clock` are unavailable, and `_PDCLIB_Exit`
halts in an endless loop. Signals use PDCLib's example in-memory
implementation. String formatting/scanning (`printf`, `snprintf`, `sscanf`,
etc.) works without a device; only the file-based stream functions are
unavailable.

## Build and run

### Firmware image

```bat
cd vnz
build_firmware.bat
```

This builds `firmware_core`, the HelloDraw application, PDCLib and the image
using the bundled MeP toolchain. Output:

```text
vnz/build/vnzimg.bin
```

### ARM application

Build `HelloDraw.vcxproj` with Visual Studio and the SCE SDK. The project:

- links the VVNZRunner userland stub library;
- copies `vnz\build\vnzimg.bin` next to the application as `vnzimg.bin`;
- expects the VVNZRunner kernel plugin to be installed and loaded.

Run the resulting application. It injects the image, performs the three sample
RPCs, maps the framebuffers and starts the render/input loop. Venezia's
`printf` output appears on the UART0 console at 115200 baud.

### Requirements

- PS Vita with the VVNZRunner plugin installed (see the
  [main README](../../README.md));
- Vita SDK/Visual Studio for the ARM application;
- the bundled MeP toolchain in `Venezia/firmware/toolchain` (or set
  `TOOLCHAIN_DIR`) for the firmware image.
