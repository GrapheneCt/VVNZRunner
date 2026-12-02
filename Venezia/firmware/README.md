# Venezia firmware

Venezia firmware image is built with the toolchain the Makefile versions
require — **GCC 4.5.4 and binutils 2.27 for `mep-elf`** — from `.bat` files, with
nothing installed on the host machine.

```
build_core.bat                  ->  build/core/libkernel.a, libdrivers.a, libutil.a
build_application.bat           ->  build/vnzimg.bin          (all media codecs, SILK included)
build_application_nosilk.bat    ->  build/nosilk/vnzimg.bin   (all media codecs, no SILK)
build_application_clean.bat     ->  build/clean/vnzimg.bin    (no media codecs at all)
```

## Contents

- [Requirements](#requirements)
- [Layout](#layout)
- [Usage](#usage)
- [Application variants](#application-variants)
- [Custom application headroom](#custom-application-headroom)
- [Section budget](#section-budget)
- [Image memory layout](#image-memory-layout)
- [Memory management](#memory-management)
- [Stack sizes and memory limits](#stack-sizes-and-memory-limits)
- [Toolchain](#toolchain)
- [Rebuilding the toolchain](#rebuilding-the-toolchain)

## Requirements

* 64-bit Windows (for bundled MeP toolchain) or your own MeP toolchain setup.
* ~200 MB free disk space.

## Layout

```
firmware_core/                 the core: kernel, drivers and runtime, as a library
firmware_application/          user/codec code with SILK, plus the final link
firmware_application_nosilk/   the same application without SILK
firmware_application_clean/    clean application: no media codecs, no media RPCs
toolchain/                     GCC 4.5.4 + binutils 2.27 + MSYS shell + provenance
```

## Usage

```
build_core.bat                      build the core static libraries
build_core.bat clean                delete build\core

build_application.bat               build the application and link build\vnzimg.bin
build_application.bat clean         delete the application build outputs

build_application_nosilk.bat        build the SILK-less application
build_application_nosilk.bat clean  delete build\nosilk

build_application_clean.bat         build the media-less application
build_application_clean.bat clean   delete build\clean

set JOBS=4                          (optional) limit parallel compiler jobs
```

The application builds always run `build_core.bat` first.  Everything is relocatable and fully portable.

* `firmware_core` compiles kernel, drivers and lib into three static libraries.  The application builds link:
  `libkernel.a`, `libdrivers.a`, the application objects, `libutil.a`, the SILK
  objects (normal build only), then `libgcc`.
* The application only depends on the core's headers (`vnz.h`, plus `api.h` /
  `unmanaged.h`).

## Application variants

| Variant | Media codecs | Potential usecase |
|---|---|---|
| `firmware_application` | all (AVC, M4V, video, AT9, MP3, AAC, CELP, SILK, NGS, AEC, JPEG) | default Venezia firmware, research |
| `firmware_application_nosilk` | all except SILK | small applications, replace SILK RPCs |
| `firmware_application_clean` | none | big applications, 91 RPC slots available |

`firmware_application_clean` keeps the non-media framework: the RPC server and
threads (`main.c`), the memory access protocol (`memory.c`), cache helpers
(`cache.c`) and the library helpers (`vnzlib.c`).  Every media RPC slot is still
present so the ARM's command numbers stay valid, but points at:

```c
static int32_t rpcUnsupported(uint32_t, uint32_t, uint32_t, uint32_t)
{
        return RPC_NOT_FOUND;      /* -2003 */
}
```
# Custom application headroom

| Image | `.application` size | `.application` end | App headroom | Binary |
|---|---|---|---|---|
| `build/vnzimg.bin` (all codecs) | `0xd7458` (881,752 B) | `0x8e8458` | 453,544 B | 951,384 B |
| `build/nosilk/vnzimg.bin` | `0xba084` (761,988 B) | `0x8cb084` | 573,308 B | 831,620 B |
| `build/clean/vnzimg.bin` | `0x3a38` (14,904 B) | `0x814a38` | 1,320,392 B | 84,536 B |

# Section budget

The per-region layout is the same for the no-SILK and media-less builds, only `.application` differs.

| Region | Start | Hard limit | Capacity | Used | Headroom | Enforced by |
|---|---|---|---|---|---|---|
| `.boot` | `0x800000` | `0x800200` | 512 B | 28 B | **484 B** | fixed address of next section (overlap error) |
| `.kernel.module` | `0x800200` | `0x800300` | 256 B | 32 B | **224 B** | fixed address of next section |
| `.kernel.configuration` | `0x800300` | `0x800500` | 512 B | 236 B | **276 B** | fixed address of next section |
| `.vectors` | `0x800500` | shifts kernel | — | 144 B | — | indirectly, via the kernel `ASSERT` |
| `.localcode` | `0x4e1000` | local RAM (`0x4e0000` + 8 KB, code at `+0x1000`) | ~4 KB | 168 B | **~3.9 KB** | **not checked by the linker** |
| `.kernel` | `0x800638` | `0x80c000` | — | 42,696 B | **4,864 B** | `ASSERT(. <= 0x80c000)` |
| `.unmanaged` | `0x80c000` | `0x80d000` | 4 KB | 848 B | **3,248 B** | `ASSERT(. <= 0x80d000)` |
| `.exception` | `0x80d000` | `0x80e000` | 4 KB | 1,780 B | **2,316 B** | `ASSERT(. <= 0x80e000)` |
| `.report` | `0x80e000` | `0x80f000` | 4 KB | 482 B | **3,614 B** | `ASSERT(. <= 0x80F000)` |
| `.kernel.shared` | LMA `0x80f000`, VMA `0xD080F000` | `0x810800` | 6 KB | 3,704 B | **2,440 B** | `ASSERT(LOADADDR + SIZEOF <= 0x810800)` |
| `.exception.local` | `0x810800` | `0x811000` | 2 KB (`. = 0x800`) | padded to 2 KB | **0 — fixed slot** | overlap with `.application` |
| `.application` | `0x811000` | `0x957000` | 1,335,296 B | 881,752 B | **453,544 B** | `ASSERT(. <= 0x957000)` |


Notes:

* `.bss` and `COMMON` live inside `.application` and are present in the image as
  zeros (see the comment in `image.ld`), so large static data grows both the
  budget and the binary.
* `.kernel` is placed at `0x800590 + sizeof(.localcode)`, so growth of
  `.vectors` or `.localcode` reduces the kernel headroom one-for-one.
* `.localcode` runs from local RAM at `0x4e1000` (`VNZ_LOCAL_RAM` is `0x4e0000`,
  8 KB). The linker does **not** check that it fits; an oversized section would
  only fail on hardware.
* The image is loaded at `0x40800000` and runs at `0x800000`. `.application` may
  grow up to the crash record at `0x957000`; `.kernel.shared` is loaded
  before the exception frames. The image file ends at the highest loaded
  section (normally `.application`) and does not extend to the crash record.

## Image memory layout

Venezia uses a 4 MiB image memblock at physical `0x40800000`; the MeP cores
execute the image at `0x800000`. Memory is reached through windows:

| Window | Virtual range | Physical range | Path |
|---|---|---|---|
| physical | `0x18000000`–`0xC0000000` | same | through the core's own caches |
| public | `0xC0000000`–`0xE0000000` | `0x18000000`–`0x28000000`, `0x40000000`–`0x50000000` | through the shared L2 |
| uncached | `0xF0000000`–`0xF8000000` | `0x1E000000`–`0x24000000`, `0x40000000`–`0x42000000` | uncached |

The image is in the `0x40000000`–`0x50000000` physical range, so its public alias
is `0xD0000000 + image VA`:

| Image VA / LMA | Contents |
|---|---|
| `0x800000` | boot vectors |
| `0x800200` | kernel header and configuration |
| `0x800500` | interrupt vectors and local-RAM code |
| `0x800638` | kernel code, rodata and data |
| `0x809D00` | per-core kernel local data and cache queues (physical window alias) |
| `0x80A320` | kernel bss (fixed address) |
| `0x80C000` | unmanaged-memory driver |
| `0x80D000` | exception driver |
| `0x80E000` | report driver |
| `0x80F000` | `.kernel.shared` far data (LMA); public VMA `0xD080F000` |
| `0x810800` | exception frames |
| `0x811000` | `.application` |
| `0x957000` | crash record (physical `0x40957000`, not part of the image file) |

The end of the 4 MiB memblock is reserved as follows:

| Physical range | Region |
|---|---|
| `0x40957000`–`0x40958000` | crash record |
| `0x40958000`–`0x40960000` | kernel pool 1 |
| `0x40960000`–`0x40A00000` | kernel pool 0 |
| `0x40A00000`–`0x40C00000` | application HEAP pool |

### Shared-data relocation

`.kernel.shared` contains the kernel globals that are accessed through the
public/L2 window (`.fardata`/`.farbss`). It previously had load address
`0x924000`, which forced the raw image to span from `0x800000` to `0x924E78`:
about 1 MiB of that file was zero padding, and `.application` would collide with
the shared data if it grew past `0x924000`.

The section now keeps its public-window VMA `0xD080F000`, so far-data addressing
and L2 coherence are unchanged, but its load address is `0x80F000`, inside the
free gap between `.report` and `.exception.local`. As a result:

- the image file ends at `.application` (currently 951,384 B, 831,620 B and
  84,536 B for the three variants);
- there is no zero gap between the application and the crash record;
- `.application` can use its full budget up to `0x957000`.

## Memory management

| State | Read access | Write access | Direct access | Access conditions / notes |
|---|---|---|---|---|
| **PRIVATE** | Permitted only for the task that changed the memory region to PRIVATE (via L1C/L2C) | Permitted only for the same task (via L1C/L2C) | Yes | Access is achieved by accessing a virtual address mapped in physical memory by L1C/L2C. |
| **PROTECTED** | Permitted for one or more tasks in the same process that requested transition to PROTECTED (via L1C/L2C) | Not permitted | Read only | Tasks must belong to the same process and have requested the transition to this state. |
| **PUBLIC** | Not permitted | Not permitted | No | Tasks with the same ATU mapping set (same process) share data; only same-process tasks may access after a state change. |
| **UNMANAGED** | Not managed by the kernel; task is responsible for cache consistency | Not managed by the kernel; task is responsible for cache consistency | Yes, outside kernel management | Excludes the kernel management region; the kernel does not manage cache consistency, so the using task must maintain it. |

## Stack sizes and memory limits

Thread stacks are allocated by the kernel, not by PDCLib and not from the
application's codec/RPC heaps.

| Thread | Stack size | Set in |
|---|---|---|
| RPC server threads (slots 0–7) | `0x400` (1 KiB) | `firmware_application/src/main.c`, `g_threadEntries` |
| System RPC server (slot 8) | `0x400` (1 KiB) | `firmware_application/src/main.c`, `g_threadEntries` |
| Interrupt / doorbell thread | `0x400` (1 KiB) | `firmware_application/src/main.c`, `g_threadEntries` |
| Application module start thread | `0x400` (1 KiB) | `firmware_core/kernel/configuration.c` |
| VThread processing resource | `0x4000` (16 KiB) | RPC 503, `vnzKernelVThreadResourceCreate(0x4000)` |

The HelloDraw sample uses `0x1000` (4 KiB) for its server, system-server and
interrupt threads because PDCLib's `printf`/RPC path needs more stack than the
Venezia application code.

### Allocation path and limit

- `vnzThreadCreate()` calls `vnzKernelThreadCreateHere()`, which takes the
  **current thread's heap**.
- At boot the idle thread uses `g_vnzKernelSystemHeap`, and the application
  module start thread inherits it; therefore the application's server and
  interrupt thread stacks come from the **system heap**.
- `vnzKernelThreadCreate()` rounds the requested size up to `0x40` and
  `vnzKernelHeapAllocateStack()` allocates it with `0x40` alignment.
- The system heap is kernel pool 1 over `VNZ_KERNEL_MEMORY_POOL0`:
  `0x40960000`–`0x40A00000`, size `0xA0000` = **640 KiB**. This region is shared
  by all thread stacks and every other system-heap allocation (thread objects,
  heap structures, VThread data), so the usable per-thread maximum depends on
  what is already allocated — there is no separate per-stack cap beyond the
  remaining system-heap space.
- `VNZ_KERNEL_MEMORY_HEAP` (`0x40A00000`, 2 MiB) and
  `VNZ_KERNEL_MEMORY_WORK` (`0x20000000`, 128 MiB) are separate regions used by
  the application-created HEAP/WORK pools after startup; they do not supply the
  initial server-thread stacks.
- Stacks grow downward, so an overflow runs into adjacent system-heap blocks
  and can corrupt thread state. Keep headroom: with ten `0x1000` sample stacks
  the stacks alone consume 40 KiB of the 640 KiB system heap.

## Toolchain

* **GCC 4.5.4** — the last GCC generation with the MeP backend, including the
  `mep_*` intrinsics (`mep_ldc`, `mep_cache`, …), built from pristine GNU source
  for a native MinGW-w64 host.
* **binutils 2.27** — `as`, `ld`, `objcopy`, … built natively from pristine
  source.  A native (LLP64) build is required: MeP complex relocations encode
  negative addends such as `symbol-1` as `#ffffffff`, and only a 32-bit
  `bfd_vma` wraps them correctly (see `toolchain/provenance/NOTES.md`).
* **MSYS2** — a trimmed userland (bash, GNU make 4.2.1, coreutils) used only as
  the build shell.

## Rebuilding the toolchain

`toolchain/provenance/` contains the scripts used to produce the bundle
(`build-deps.sh`, `build-binutils.sh`, `build-gcc.sh`, `build-libgcc.sh`) and
the notes on the patches they need.
