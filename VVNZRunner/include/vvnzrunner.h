#ifndef _VVNZRUNNER_H
#define _VVNZRUNNER_H

#include <stdint.h>
#include <scetypes.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Inject custom Venezia image
 *
 * @param[in] firmwareFilePath - path to the firmware binary image
 *
 * @return SCE_OK, <0 on error.
 */
int vnzBridgeInit(const char *firmwareFilePath);

/**
 * Remove custom Venezia image
 *
 * @return SCE_OK, <0 on error.
 */
int vnzBridgeTerm();

/**
 * Arguments of vnzBridgeExec() and vnzBridgeExecNoSuspend()
 *
 * The wrapper passes the DSP0 VThread exec group as RPC argument 0; the Venezia
 * handlers receive it as their VnzKernelVThreadResource *.  The user arguments
 * arg1..arg3 are passed as RPC arguments 1..3 (there is no arg4 anymore).
 * mode only selects what happens with the uarg block:
 * - VNZ_BRIDGE_EXEC_UARGS_MODE_NONE: no payload, only the RPC arguments
 * - VNZ_BRIDGE_EXEC_UARGS_MODE_SPRAM: pass uarg through the SPRAM scratch buffer.
 *                                     Faster, uarg size is limited by VNZ_BRIDGE_EXEC_UARGS_MODE_SPRAM_SIZE_LIMIT bytes
 * - VNZ_BRIDGE_EXEC_UARGS_MODE_DMA: pass uarg through the vnz wrapper communication memory.
 *                                   Slower, uarg size is limited by VNZ_BRIDGE_EXEC_UARGS_MODE_DMA_SIZE_LIMIT bytes
 * In both payload modes the kernel writes a { Venezia paddr, size } descriptor to
 * VNZ_BRIDGE_EXEC_SPRAM_DESCRIPTOR_OFFSET; the Venezia firmware should read it from there.
 */
typedef struct VnzBridgeExecParam {
	unsigned int rpc;
	unsigned int arg1;
	unsigned int arg2;
	unsigned int arg3;
	unsigned int mode;
	void *uarg;
	unsigned int uargsz;
} VnzBridgeExecParam;

#define VNZ_BRIDGE_EXEC_UARGS_MODE_NONE		0	//<<< no payload, only the four RPC arguments */
#define VNZ_BRIDGE_EXEC_UARGS_MODE_SPRAM	1	//<<< pass uarg through the SPRAM scratch buffer. Faster, uarg size is limited by VNZ_BRIDGE_EXEC_UARGS_MODE_SPRAM_SIZE_LIMIT bytes */
#define VNZ_BRIDGE_EXEC_UARGS_MODE_DMA		2	//<<< pass uarg through the vnz wrapper communication memory. Slower, uarg size is limited by VNZ_BRIDGE_EXEC_UARGS_MODE_DMA_SIZE_LIMIT bytes */

/*
 * SPRAM offset of the { Venezia paddr, size } descriptor written in the payload modes
 */
#define VNZ_BRIDGE_EXEC_SPRAM_DESCRIPTOR_OFFSET	0xE00

/*
 * SPRAM offset of the payload of VNZ_BRIDGE_EXEC_UARGS_MODE_SPRAM
 */
#define VNZ_BRIDGE_EXEC_SPRAM_PAYLOAD_OFFSET		0xF00

/*
 * Largest uarg of VNZ_BRIDGE_EXEC_ARGS_SPRAM (RPC argument slots 11-15)
 */
#define VNZ_BRIDGE_EXEC_UARGS_MODE_SPRAM_SIZE_LIMIT	0x500

/*
 * Largest uarg of VNZ_BRIDGE_EXEC_ARGS_PACK (the SPRAM communication heap is 0x1EC00 bytes in total)
 */
#define VNZ_BRIDGE_EXEC_UARGS_MODE_DMA_SIZE_LIMIT	0x10000

/*
 * RPC ids at and above this value are the wrapper's internal services and are rejected
 */
#define VNZ_BRIDGE_EXEC_RPC_ID_MAX	0x1F0

/**
 * Debug options of vnzBridgeSetDebugOption()
 */
typedef enum VnzBridgeDebugOption {
	VNZ_BRIDGE_DEBUG_OPTION_EXEC_TIMEOUT = 0,	//<<< value is the Bridge Exec stall timeout in milliseconds
	VNZ_BRIDGE_DEBUG_OPTION_CRASH_DUMP = 1,		//<<< value is one of VNZ_BRIDGE_CRASH_DUMP_*
} VnzBridgeDebugOption;

/**
 * Values of VNZ_BRIDGE_DEBUG_OPTION_CRASH_DUMP
 */
#define VNZ_BRIDGE_CRASH_DUMP_STDOUT	0	//<<< print the crash record to the debug output
#define VNZ_BRIDGE_CRASH_DUMP_FILE		1	//<<< write the crash record to ux0:data/vnz-crashdump-XXXXXXXX.txt

/**
 * Set a Bridge debug option.
 *
 * VNZ_BRIDGE_DEBUG_OPTION_EXEC_TIMEOUT sets the Bridge Exec stall timeout. If a
 * vnzBridgeExec()/vnzBridgeExecNoSuspend() call is still blocked after this many
 * milliseconds, the wrapper dumps the Venezia crash record. 0 disables the stall
 * dump. Default is 5000 ms.
 *
 * VNZ_BRIDGE_DEBUG_OPTION_CRASH_DUMP selects where the crash record is dumped:
 * VNZ_BRIDGE_CRASH_DUMP_STDOUT (default) or VNZ_BRIDGE_CRASH_DUMP_FILE. Each
 * file dump creates a new ux0:data/vnz-crashdump-XXXXXXXX.txt, where XXXXXXXX
 * is a unique identifier.
 *
 * @param[in] option - option to set
 * @param[in] value - option value
 *
 * @return SCE_OK, <0 on error.
 */
int vnzBridgeSetDebugOption(VnzBridgeDebugOption option, unsigned int value);

/**
 * Execute an RPC on Venezia. This is the userland path to sceCodecEngineRpcCallGenericThunk2().
 *
 * @param[in] pParam - RPC call parameters
 *
 * @return RPC result, <0 on error.
 */
int vnzBridgeExec(VnzBridgeExecParam *pParam);

/**
 * Execute an RPC on Venezia without the internal process suspend safeguard
 * [WARNING] This call needs to be externally guarded with vnzLockProcessSuspend() and vnzUnlockProcessSuspend()
 *
 * @param[in] pParam - RPC id, the four arguments, the payload mode and the payload block
 *
 * @return RPC result, <0 on error.
 */
int vnzBridgeExecNoSuspend(VnzBridgeExecParam *pParam);

/**
 * Lock process suspend core. Use this function only when preparing vnzBridgeExecNoSuspend() call
 *
 * @return SCE_OK, <0 on error.
 */
int vnzLockProcessSuspend();

/**
 * Unlock process suspend core. Use this function only when finishing vnzBridgeExecNoSuspend() call
 *
 * @return SCE_OK, <0 on error.
 */
int vnzUnlockProcessSuspend();

/**
 * Get value of Venezia SPRAM at specified offset, interpreted as int
 *
 * @param[in] offset - offset in SPRAM to get the value from
 *
 * @return SPRAM value.
 */
int vnzBridgeGetSpramValue(unsigned int offset);

/**
 * Copy data block from ARM RAM to Venezia SPRAM
 *
 * @param[in] src - address of data to copy
 * @param[in] size - size of data to copy
 * @param[in] spramOffset - starting offset in SPRAM
 *
 * @return SCE_OK, <0 on error.
 */
int vnzBridgeMemcpyToSpram(void *src, unsigned int size, unsigned int spramOffset);

/**
 * Copy data block from Venezia SPRAM to ARM RAM
 *
 * @param[in] dst - address of buffer to hold copied data
 * @param[in] size - size of data to copy
 * @param[in] spramOffset - starting offset in SPRAM
 *
 * @return SCE_OK, <0 on error.
 */
int vnzBridgeMemcpyFromSpram(void *dst, unsigned int size, unsigned int spramOffset);

/**
 * Map memory to Venezia. To ensure cache coherence memory must be 256 bytes aligned
 *
 * @param[in] vaddr - address of memory
 * @param[in] size - size of memory
 * @param[out] vnzPaddr - mapped Venezia paddr. Do not use this value on user side, only pass as argument to MeP code
 * @param[in] isVnzWritable - 0 - map memory as RO, 1 - map memory as RW
 *
 * @return SCE_OK, <0 on error.
 */
int vnzBridgeMapMemory(void *vaddr, unsigned int size, void **vnzPaddr, int isVnzWritable);

/**
 * Unmap memory from Venezia
 *
 * @param[in] vaddr - address of memory
 * @param[in] size - size of memory
 * @param[in] isVnzWritable - must be the same value as was passed to vnzBridgeMapMemory()
 *
 * @return SCE_OK, <0 on error.
 */
int vnzBridgeUnmapMemory(void *vaddr, unsigned int size, int isVnzWritable);

/**
 * Get clock frequency of Venezia for active code execution
 *
 * @param[in] vaddr - address of memory
 * @param[in] size - size of memory
 * @param[out] vnzPaddr - mapped Venezia paddr. Do not use this value on user side, only pass as argument to MeP code
 * @param[in] isVnzWritable - 0 - map memory as RO, 1 - map memory as RW
 *
 * @return frequency value in MHz.
 */
int vnzBridgeGetVeneziaExecClockFrequency();

/**
 * Set clock frequency of Venezia for active code execution. Default value is 166 MHz
 *
 * @param[in] clock - target clock frequency
 *
 * @return SCE_OK, <0 on error.
 */
int vnzBridgeSetVeneziaExecClockFrequency(int clock);

/**
 * Allocate Venezia memory from unmapped memblock
 * Allocated memory is mapped as PUBLIC on Venezia side 
 *
 * @param[in] uid - UID of unmapped memblock obtained with sceCodecEngineOpenUnmapMemBlock()
 * @param[in] size - size of the memory to allocate
 * @param[in] alignment - alignment of the memory to allocate
 * @param[out] vnzVaddr - mapped Venezia address. Do not use this value on user side, only pass as argument to MeP code
 *
 * @return SCE_OK, <0 on error.
 */
int vnzBridgeAllocUnmapMemory(SceUID uid, SceUInt32 size, SceUInt32 alignment, void **vnzVaddr);

/**
 * Free Venezia memory from unmapped memblock
 *
 * @param[in] uid - UID of unmapped memblock obtained with sceCodecEngineOpenUnmapMemBlock()
 * @param[in] vnzVaddr - mapped Venezia address
 * @param[in] size - size of the memory
 *
 * @return SCE_OK, <0 on error.
 */
int vnzBridgeFreeUnmapMemory(SceUID uid, void *vnzVaddr, SceUInt32 size);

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

/**
 * Get extended Venezia core load info
 * Usage is the same as sceCodecEnginePmonGetProcessorLoad(), please see libcodecengine-Overview for more details
 *
 * @param[out] data - structure to hold core load info
 *
 * @return SCE_OK, <0 on error.
 */
int sceCodecEnginePmonGetProcessorLoadExt(SceCodecEnginePmonProcessorLoadExt *data);

#ifndef VVNZRUNNER_BUILD

int _sceCodecEngineUnmapPAtoUserVA(void *paddr, SceUIntVAddr *memory);
int _sceCodecEngineUnmapUserVAtoPA(SceUIntVAddr memory, void **paddr);
int _sceCodecEngineUnmapKernelVAtoUserVA(SceUIntVAddr kernelMemory, SceUIntVAddr *memory);
int _sceCodecEngineUnmapUserVAtoKernelVA(SceUIntVAddr memory, SceUIntVAddr *kernelMemory);
int _sceCodecEngineRegisterUnmapMemory(SceUIntVAddr memory, SceUInt32 size);
int _sceCodecEngineUnregisterUnmapMemory(SceUIntVAddr memory, SceUInt32 size);
void *_sceCodecEngineOpenPublicMemory(void *paddr, SceUInt32 size);
void *_sceCodecEngineClosePublicMemory(void *vnzVaddr, SceUInt32 size);

/**
 * Convert physical address within unmapped memory to user virtual address
 *
 * @param[in] paddr - physical address
 * @param[out] memory - user virtual address
 *
 * @return SCE_OK, <0 on error.
 */
#define  sceCodecEngineUnmapPAtoUserVA _sceCodecEngineUnmapPAtoUserVA

/**
 * Convert user virtual address within unmapped memory to physical address
 *
 * @param[in] memory - user virtual address
 * @param[out] paddr - physical address
 *
 * @return SCE_OK, <0 on error.
 */
#define  sceCodecEngineUnmapUserVAtoPA _sceCodecEngineUnmapUserVAtoPA

/**
 * Convert kernel virtual address within unmapped memory to user virtual address
 *
 * @param[in] kernelMemory - kernel virtual address
 * @param[out] memory - user virtual address
 *
 * @return SCE_OK, <0 on error.
 */
#define  sceCodecEngineUnmapKernelVAtoUserVA _sceCodecEngineUnmapKernelVAtoUserVA

/**
 * Convert user virtual address within unmapped memory to kernel virtual address
 *
 * @param[in] memory - user virtual address
 * @param[out] kernelMemory - kernel virtual address
 *
 * @return SCE_OK, <0 on error.
 */
#define  sceCodecEngineUnmapUserVAtoKernelVA _sceCodecEngineUnmapUserVAtoKernelVA

/**
 * Register unmapped memory allocation as used
 *
 * @param[in] memory - user virtual address
 * @param[in] size - memory size
 *
 * @return SCE_OK, <0 on error.
 */
#define  sceCodecEngineRegisterUnmapMemory _sceCodecEngineRegisterUnmapMemory

/**
 * Unregister unmapped memory allocation as used
 *
 * @param[in] memory - user virtual address
 * @param[in] size - memory size
 *
 * @return SCE_OK, <0 on error.
 */
#define  sceCodecEngineUnregisterUnmapMemory _sceCodecEngineUnregisterUnmapMemory

/**
 * Open physical memory as PUBLIC on Venezia side
 *
 * @param[in] paddr - physical address
 * @param[in] size - memory size
 *
 * @return Venezia address of opened memory.
 */
#define  sceCodecEngineOpenPublicMemory _sceCodecEngineOpenPublicMemory

 /**
  * Open physical memory as PUBLIC on Venezia side
  *
  * @param[in] vnzVaddr - Venezia address
  * @param[in] size - memory size
  *
  * @return SCE_OK, <0 on error.
  */
#define  sceCodecEngineClosePublicMemory _sceCodecEngineClosePublicMemory

#endif

#ifdef __cplusplus
}
#endif

#endif /* _VVNZRUNNER_H */
