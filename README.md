# VVNZRunner

Kernel plugin for the PS Vita that provides a userland API for running custom Toshiba MeP firmware on
Venezia and for talking to that firmware over an RPC bridge. It also
provides helpers for mapping ARM memory into Venezia's address space, reading and writing SPRAM,
controlling Venezia's clock and querying its core load.

The original idea comes from the PS Vita Henkaku wiki article
[Venezia](https://wiki.henkaku.xyz/vita/Venezia).

VVNZRunner injects firmware images with a cold boot of Venezia: every `vnzBridgeInit()` and every `vnzBridgeTerm()` suspends Venezia, writes the wanted image into its memory and then cold boots the MeP cores with that image.

![VVNZRunner logo](https://github.com/GrapheneCt/VVNZRunner/blob/main/logo.png?raw=true)

## Contents

- [Features](#features)
- [Requirements](#requirements)
- [Installation](#installation)
- [Sample/Quick start](#sample/quick-start)
- [ARM side](#arm-side)
  - [Image management](#image-management)
  - [Venezia RPC](#venezia-rpc)
  - [Debug options](#debug-options)
  - [SPRAM access](#spram-access)
  - [Memory mapping](#memory-mapping)
  - [Unmapped memblock helpers](#unmapped-memblock-helpers)
  - [Clock control](#clock-control)
  - [Core load](#core-load)
  - [Re-exported wrapper helpers](#re-exported-wrapper-helpers)
  - [Complete example](#complete-example)
  - [Diagnostics](#diagnostics)
- [Shared side](#shared-side)
  - [SPRAM window](#spram-window)
  - [SPRAM layout](#spram-layout)
  - [RPC argument slot](#rpc-argument-slot)
  - [Exec payload descriptor](#exec-payload-descriptor)
  - [Shared DRAM buffers](#shared-dram-buffers)
- [Venezia side](#venezia-side)
- [Credits](#credits)

## Features

- Inject a user-provided Venezia firmware image and restore the original
- Call any non-system Venezia RPC from userland: four arguments plus an optional payload
- **SPRAM mode**: payload up to `0x500` bytes through unused SPRAM RPC slots (fast)
- **DMA mode**: payload up to `0x10000` bytes through the wrapper communication memory (default codec path, slower)
- Map ARM memory into Venezia's public memory window as read-only or read-write
- Copy data between ARM memory and Venezia SPRAM
- Control Venezia's execution clock and query per-core load
- Automatically restore the original firmware when the owning process exits or is killed

## Requirements

- Venezia must be fully idle while injecting: no app may be using codecs; the plugin queries Venezia PMON first and returns `EBUSY` if Venezia is busy
- Size of the user-provided firmware image must not exceed the size of the original

## Installation

1. Copy `VVNZRunner.skprx` to `ur0:tai/`.
2. Add the plugin to `ur0:tai/config.txt` under KERNEL section

## Sample / Quick start

Sample and the readme for it can be found here.

## ARM side

The ARM side is the userland syscall library `VVNZRunner`. Include `VVNZRunner/include/vvnzrunner.h`
and link the `libVVNZRunner_stub.a`. All functions below are called from userland and
return `SCE_OK` (zero) or a negative `SCE_ERROR_ERRNO_*`/`SCE_*` error.

### Image management

**`int vnzBridgeInit(const char *firmwareFilePath)`**

Replaces the running Venezia firmware with the image stored at `firmwareFilePath` and cold boots it.

- The path is resolved by FIOS in the calling process. Paths with virtual drives are accepted.
- The file must be a complete flat firmware image in the layout produced by the firmware's `image.ld`.
  It is loaded into the 4 MiB Venezia image memblock at physical `0x40800000` and run at `0x800000`.
  Its size must be greater than zero and must not exceed the memblock size (`0x400000` bytes).
- Only the prefix covered by the file is replaced; the rest of the memblock keeps the pristine image.
  Images built from this repository end at the last used section (normally `.application`) and are
  much smaller than the memblock.
- Venezia must be idle: the function returns `EBUSY` when Venezia PMON reports any activity.
- Only one process may own the injected image at a time (`EALREADY` otherwise). The registration is
  released by `vnzBridgeTerm()`, and automatically by the plugin when the owning process exits or is
  killed.

Returns `SCE_OK` on success, otherwise `EINVAL`, `EALREADY`, `EBUSY`, `E2BIG`, `EIO`, `ETIMEDOUT`
or an error propagated from the system services used.

If any step fails after the image memory has been touched, the plugin cold boots the pristine image
instead of resuming, so the console always comes back on working firmware; the failure code is
returned to the caller.

**`int vnzBridgeTerm()`**

Restores the original Venezia firmware with the same suspend → pristine image → cold boot cycle and
releases the registration. Returns `SCE_OK`, `EALREADY` if no image is registered, or another
negative error.

The restore is a cold boot, the previous Venezia session (codec state, threads, heaps)
is not preserved.

### Venezia RPC

`vnzBridgeExec()` is the userland path to the wrapper's `sceCodecEngineRpcCallGenericThunk2()`.
The four arguments are always delivered exactly as given; `mode` only controls what happens with the
optional payload:

```c
typedef struct VnzBridgeExecParam {
	unsigned int rpc;
	unsigned int arg1;
	unsigned int arg2;
	unsigned int arg3;
	unsigned int arg4;
	unsigned int mode;
	void *uarg;
	unsigned int uargsz;
} VnzBridgeExecParam;

int vnzBridgeExec(VnzBridgeExecParam *pParam);
int vnzBridgeExecNoSuspend(VnzBridgeExecParam *pParam);
```

| mode | `uarg` | effect |
|---|---|---|
| `VNZ_BRIDGE_EXEC_UARGS_MODE_NONE` | ignored | no payload; only the four arguments are passed |
| `VNZ_BRIDGE_EXEC_UARGS_MODE_SPRAM` | payload, at most `VNZ_BRIDGE_EXEC_UARGS_MODE_SPRAM_SIZE_LIMIT` (`0x500`) | copied to the unused SPRAM RPC slots; copied back after the call |
| `VNZ_BRIDGE_EXEC_UARGS_MODE_DMA` | payload, at most `VNZ_BRIDGE_EXEC_UARGS_MODE_DMA_SIZE_LIMIT` (`0x10000`) | copied through the wrapper communication memory; copied back after the call |

The return value is the RPC result, or a negative error (`EINVAL`, `EPERM`, `E2BIG` or a copy
error).

In both payload modes the kernel publishes the payload for the firmware in the fixed descriptor
slot:

```
SPRAM + 0xE00:  u32 paddr   // Venezia physical address of the payload
                u32 size    // payload size
SPRAM + 0xF00:  payload of the SPRAM mode
```

The firmware reads the descriptor at the uncached address `0xF1840E00`
(`vnzToUncached(SPRAM + 0xE00)`) and opens the payload with the Venezia memory management protocol:

```c
int32_t rpcCustom(uint32_t arg1, uint32_t arg2, uint32_t arg3, uint32_t arg4)
{
	volatile uint32_t *descriptor = (volatile uint32_t *)0xF1840E00u;
	volatile void *data = (volatile void *)enterMemoryAccessProtocol(descriptor[0], descriptor[1]);

	/* use arg1..arg4 and data */

	leaveMemoryAccessProtocol((uint32_t)data, descriptor[1]);
	return 0;
}
```

Rules and notes:

- `rpc` must be below `0x1F0`. Ids `0x1F0`–`0x1FF` are the wrapper's internal services (heaps,
  public memory, VThread, power) and are rejected with `EPERM`. The system RPCs live on the
  debug/system slot and are not reachable through this interface. The free id range `455`–`495` is
  a good place for custom firmware RPCs.
- The payload is copied back to `uarg` after the call, so the buffer has to be writable; the
  firmware may return data through it.
- The DMA mode uses the wrapper communication memory the same way Sony's codec drivers do. Keep DMA payloads small and prefer the SPRAM mode when the payload fits.
- `vnzBridgeExec()` takes the codec engine's process-suspend lock around the call, preventing the ARM application from suspending or exiting while RPC call is active.
  `vnzBridgeExecNoSuspend()` does not; guard it yourself with `vnzLockProcessSuspend()` and
  `vnzUnlockProcessSuspend()`. This allows for more effective issuing of successive RPC calls since
  process can be locked and unlocked only once for all of them.
- RPCs may be issued without injecting an image; the plugin only has to be loaded.

```c
typedef struct { unsigned int opcode; unsigned int value; } VnzJob;

VnzJob job = { 1, 0x1234 };
VnzBridgeExecParam param = { 456, 0, 0, 0, 0, VNZ_BRIDGE_EXEC_UARGS_MODE_SPRAM, &job, sizeof(job) };
int result = vnzBridgeExec(&param);
```

### Debug options

If a Venezia RPC stalls, the plugin can dump the MeP firmware's crash record. The Venezia kernel
writes this record to its `VNZ_KERNEL_MEMORY_CRASH` region (physical `0x40957000`, magic
`0xDEAD0001`) when a MeP core hits a fatal exception. The ARM side reads it through the mapped
Venezia image and reports:

- the header: magic, version, core count and exception number;
- one `EPC/PC` pair per core in the `Crash PCs` line;
- for each core: general registers `r0`–`r15` and the control state (`PC`, `PSW`, `EPC`,
  exception cause and `NPC`).

This usually identifies the crashed core, the faulting PC and the register state at the time of the
exception. If no crash record is present (magic is not `0xDEAD0001`), only the header line is
dumped; a firmware hang without an exception therefore has no core register state.

**`int vnzBridgeSetDebugOption(VnzBridgeDebugOption option, unsigned int value)`**

Configures the plugin's debugging behavior. Two options are available:

| option | value | effect |
|---|---|---|
| `VNZ_BRIDGE_DEBUG_OPTION_EXEC_TIMEOUT` | milliseconds, up to `600000` | if a `vnzBridgeExec()`/`vnzBridgeExecNoSuspend()` call is still blocked after this time, the Venezia crash record is dumped. `0` disables the stall dump. Default is `5000`. |
| `VNZ_BRIDGE_DEBUG_OPTION_CRASH_DUMP` | `VNZ_BRIDGE_CRASH_DUMP_STDOUT` or `VNZ_BRIDGE_CRASH_DUMP_FILE` | selects where the crash record is dumped. Default is stdout. |

`VNZ_BRIDGE_CRASH_DUMP_FILE` writes each dump to a new file:

```
ux0:data/vnz-crashdump-XXXXXXXX.txt
```

`XXXXXXXX` is a unique identifier generated for every dump. The file contains the same crash
record, PC and per-core register values that are otherwise printed to the debug output; only the
file path is printed to the debug output. If the file cannot be opened, the error is printed and
the dump automatically falls back to stdout.

```c
vnzBridgeSetDebugOption(VNZ_BRIDGE_DEBUG_OPTION_EXEC_TIMEOUT, 10000);
vnzBridgeSetDebugOption(VNZ_BRIDGE_DEBUG_OPTION_CRASH_DUMP, VNZ_BRIDGE_CRASH_DUMP_FILE);
```

### SPRAM access

Venezia SPRAM is a 128 KiB memory that both the ARM and the firmware can see. The wrapper manages
most of it; the layout and the regions userland is allowed to use are described in the
[Shared side](#spram-layout) section.

**`int vnzBridgeGetSpramValue(unsigned int offset)`**

Returns the 32-bit value at `offset` in SPRAM as an `int`. Returns `ERANGE` when the implementation
considers the offset out of range; keep the offset inside the 128 KiB window.

**`int vnzBridgeMemcpyToSpram(void *src, unsigned int size, unsigned int spramOffset)`**

**`int vnzBridgeMemcpyFromSpram(void *dst, unsigned int size, unsigned int spramOffset)`**

Copy a block between userland memory and SPRAM. Keep `spramOffset + size` inside the 128 KiB window.

### Memory mapping

ARM memory that the firmware has to read or write must be mapped into Venezia's address space first.

**`int vnzBridgeMapMemory(void *vaddr, unsigned int size, void **vnzPaddr, int isVnzWritable)`**

Maps an ARM buffer as public memory on Venezia and writes its Venezia physical address to
`*vnzPaddr`. `vaddr` and `size` must be 256-byte aligned so cache coherence can be maintained.
`isVnzWritable` selects read-only (`0`) or read-write (`1`) access.

The returned physical address is meant to be passed to the firmware as an RPC argument. Do not
dereference it on the ARM side.

**`int vnzBridgeUnmapMemory(void *vaddr, unsigned int size, int isVnzWritable)`**

Unmaps the buffer. Pass the same address, size and `isVnzWritable` value that were given to
`vnzBridgeMapMemory()`, and only after the firmware is done with the memory. For read-write mappings
the ARM data cache and L2 are invalidated as well.

```c
void *paddr = NULL;

vnzBridgeMapMemory(buffer, size, &paddr, 1);
/* pass paddr to the firmware over RPC */
vnzBridgeUnmapMemory(buffer, size, 1);
```

### Unmapped memblock helpers

These helpers manage memory inside an unmapped memblock obtained from the codec engine, for cases
where the plain mapping helpers are not enough.

**`int vnzBridgeAllocUnmapMemory(SceUID uid, SceUInt32 size, SceUInt32 alignment, void **vnzVaddr)`**

Allocates memory from the unmap memblock `uid` (from `sceCodecEngineOpenUnmapMemBlock()`), opens it
as public memory on Venezia and stores its Venezia address in `*vnzVaddr`.

**`int vnzBridgeFreeUnmapMemory(SceUID uid, void *vnzVaddr, SceUInt32 size)`**

Closes the public memory and frees it back to the unmap memblock.

### Clock control

**`int vnzBridgeGetVeneziaExecClockFrequency()`**

Returns the current Venezia execution clock in MHz.

**`int vnzBridgeSetVeneziaExecClockFrequency(int clock)`**

Sets the execution clock used while the registered process is running. Supported values, in MHz:
`41`, `55`, `83`, `111`, `166`, `222`, `333`. The default is `166`; the value is reset to `166` when
the registered process stops. Returns `EINVAL` for an unsupported frequency.

### Core load

**`int sceCodecEnginePmonGetProcessorLoadExt(SceCodecEnginePmonProcessorLoadExt *data)`**

Fills a structure with the load of the eight Venezia cores, the average and the peak:

```c
typedef struct SceCodecEnginePmonProcessorLoadExt {
	int core0;
	int core1;
	int core2;
	int core3;
	int core4;
	int core5;
	int core6;
	int core7;
	int average;
	int peak;
} SceCodecEnginePmonProcessorLoadExt;
```

The data is the same as `sceCodecEnginePmonGetProcessorLoad()`, extended with the per-core values.

### Re-exported wrapper helpers

These calls re-export `SceCodecEngineWrapperForDriver` helpers for userland code. They use the
calling process as the owner.

| function | purpose |
|---|---|
| `sceCodecEngineUnmapPAtoUserVA(void *paddr, SceUIntVAddr *memory)` | unmapped memory: physical to user address |
| `sceCodecEngineUnmapUserVAtoPA(SceUIntVAddr memory, void **paddr)` | unmapped memory: user to physical address |
| `sceCodecEngineUnmapKernelVAtoUserVA(SceUIntVAddr kernelMemory, SceUIntVAddr *memory)` | unmapped memory: kernel to user address |
| `sceCodecEngineUnmapUserVAtoKernelVA(SceUIntVAddr memory, SceUIntVAddr *kernelMemory)` | unmapped memory: user to kernel address |
| `sceCodecEngineRegisterUnmapMemory(SceUIntVAddr memory, SceUInt32 size)` | register an unmapped allocation |
| `sceCodecEngineUnregisterUnmapMemory(SceUIntVAddr memory, SceUInt32 size)` | unregister an unmapped allocation |
| `sceCodecEngineOpenPublicMemory(void *paddr, SceUInt32 size)` | open physical memory as public memory on Venezia, returns its Venezia address |
| `sceCodecEngineClosePublicMemory(void *vnzVaddr, SceUInt32 size)` | close public memory, returns its physical address |

### Complete example

```c
#include <stdio.h>
#include <kernel.h>
#include "vvnzrunner.h"

#define RPC_CUSTOM 456

typedef struct
{
	unsigned int opcode;
	unsigned int value;
} VnzJob;

int main()
{
	VnzJob job = { 1, 0x1234 };
	VnzBridgeExecParam param;
	int ret = 0;

	ret = vnzBridgeInit("app0:vnz_test.bin");
	if (ret != SCE_OK)
	{
		printf("vnzBridgeInit failed: 0x%08X\n", ret);
		return 0;
	}

	param.rpc = RPC_CUSTOM;
	param.arg1 = 0;
	param.arg2 = 0;
	param.arg3 = 0;
	param.arg4 = 0;
	param.mode = VNZ_BRIDGE_EXEC_UARGS_MODE_SPRAM;
	param.uarg = &job;
	param.uargsz = sizeof(job);

	ret = vnzBridgeExec(&param);
	printf("RPC result: 0x%08X\n", ret);

	vnzBridgeTerm();
	return 0;
}
```

### Diagnostics

- `EBUSY` from `vnzBridgeInit()` means Venezia is not idle or could not be suspended; close any
  media app and retry, or reboot.
- `E2BIG` from `vnzBridgeInit()` means the image file is empty or larger than the real firmware
  image; pass a complete image built from the original loader output.
- `ETIMEDOUT` from `vnzBridgeInit()`/`vnzBridgeTerm()` means the MeP cores did not boot the image.
  The plugin cold boots the pristine image so the console stays usable; capture the Debug log and
  check the internal offsets.
- `EPERM` from `vnzBridgeExec()` means the selected RPC id is reserved for the wrapper.
- Debug builds print the `[VVNZRunner]` progress lines to the kernel log; Release builds compile
  them out.

## Shared side

Memory and protocol that both sides see. This section is for Venezia firmware development; the
userland API is described above.

### SPRAM window

SPRAM is a small 128 KiB SRAM that the ARM and the MeP cores can both access directly.

| view | address |
|---|---|
| Venezia physical (paddr) | `0x1F840000` |
| ARM kernel mapping | `0x28100000` (fixed, non-cacheable) |
| MeP uncached mapping | `0xF1840000` (`vnzToUncached(paddr)`) |
| size | `0x20000` (128 KiB) |

Conversions between the views:

```
paddr     = 0x1F840000 + (armVa   - 0x28100000)
mepVa     = vnzToUncached(paddr)          // 0xF1840000 + (paddr - 0x1F840000)
```

### SPRAM layout

| offset | size | managed by | contents |
|---|---|---|---|
| `0x0000` | `0x4` | firmware | boot state word: `0x1` booting, `0x8` ready, `0x10000` powered down, `0x80000` suspended |
| `0x0004` | `0x4` | firmware | worker core count |
| `0x0008` | `0x3F8` | wrapper | mailbox words, reserved |
| `0x0400` | `0x900` | wrapper | RPC argument slots 0-8 |
| `0x0D00` | `0x100` | cold boot | RPC argument slot 9: VThread resource holder |
| `0x0E00` | `0x10` | ARM bridge | exec payload descriptor |
| `0x0F00` | `0x500` | ARM bridge | SPRAM-mode exec payload |
| `0x1400` | `0x1EC00` | wrapper | communication memory heap (DMA-mode payloads) |

Notes:

- The first `0x1400` bytes are saved and restored by the wrapper around a system suspend, so the RPC
  area survives suspend/resume. The communication heap is re-created on resume.
- The descriptor at `0x0E00` and the payload at `0x0F00` are valid only while an `vnzBridgeExec()`
  call is in flight; treat them as scratch otherwise.
- Regions marked "wrapper" or "cold boot" are owned by the plugin and the wrapper: do not repurpose
  them. A firmware handler only writes the documented `result`/status words of the slot it serves.
  For your own shared data, use the exec payload or a mapped DRAM buffer (see below).

### RPC argument slot

There are 16 slots of `0x100` bytes at `SPRAM + 0x400`; slot `n` starts at `SPRAM + 0x400 + n * 0x100`.
The ARM wrapper writes the slot and rings the corresponding doorbell; the firmware's server thread
runs the handler and rings back with the result. The ARM bridge submits calls through slots 0-7 (the
firmware's server threads); slot 8 is the debug/system slot and is not reachable from
`vnzBridgeExec()`.

The firmware sees this layout in its slot:

| offset | field |
|---|---|
| `0x00` | command: function id in bits 0-8, flags in the upper bits (`RPC_NOTIFY_DONE` = `0x10000`, `RPC_NOTIFY_STARTED` = `0x20000`) |
| `0x04` | sequence (set by the ARM wrapper) |
| `0x08` | argument 1 |
| `0x0C` | argument 2 |
| `0x10` | argument 3 |
| `0x14` | argument 4 |
| `0x18` | result: the handler writes its return value here |
| `0x1C` | completion status: `RPC_STARTED` = `0x1`, `RPC_DONE` = `0x2` |
| `0x20` | calling process id (set by the ARM wrapper) |

`vnzBridgeExec()` uses the blocking wrapper call: it adds the notify-done flag, waits for the
firmware to write `result`/`0x2` and ring the doorbell, then returns `result` to the caller.

### Exec payload descriptor

The descriptor at `SPRAM + 0xE00` is written by the ARM bridge in the payload modes:

| word | contents |
|---|---|
| `+0x00` | Venezia physical address of the payload |
| `+0x04` | payload size in bytes |
| `+0x08` | zero |
| `+0x0C` | zero |

- `VNZ_BRIDGE_EXEC_UARGS_MODE_SPRAM`: the payload is at `SPRAM + 0xF00`, up to `0x500` bytes.
- `VNZ_BRIDGE_EXEC_UARGS_MODE_DMA`: the payload is inside the wrapper communication heap, up to
  `0x10000` bytes.
- `VNZ_BRIDGE_EXEC_UARGS_MODE_NONE`: the descriptor is zeroed.

The firmware reads the descriptor as plain memory (`0xF1840E00`) and then opens the payload with the
memory management protocol; see the [Venezia RPC](#venezia-rpc) section for a handler example. The
ARM bridge copies the payload back to the caller after the RPC completes.

### Shared RAM buffers

For payloads that are too large for SPRAM and the communication heap, or that have to stay alive
across several RPCs, map an ARM buffer instead:

1. ARM: `vnzBridgeMapMemory(buffer, size, &paddr, writable)` with 256-byte aligned arguments.
2. ARM: pass `paddr` to the firmware in one of the four RPC arguments.
3. Firmware: `enterMemoryAccessProtocol(paddr, size)`, use the memory, then
   `leaveMemoryAccessProtocol()`.
4. ARM: `vnzBridgeUnmapMemory()` after the firmware is done with the buffer.

## Venezia side

The MeP firmware side — kernel, drivers, application and image layout — is described in the
[Venezia firmware README](Venezia/firmware/README.md).

## Credits

[shoui520/psp2](https://github.com/shoui520/psp2) — Venezia firmware RE that made this project possible.
