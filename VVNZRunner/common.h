#ifndef _VVNZRUNNER_COMMON_H
#define _VVNZRUNNER_COMMON_H

#include <stdint.h>
#include <scetypes.h>

#ifdef NDEBUG
//#define sceDebugPrintf
#endif

#define ALIGN(x, a)	(((x) + ((a) - 1)) & ~((a) - 1))

#define IS_SIZE_ALIGNED( sizeToTest, PowerOfTwo )  \
		(((sizeToTest) & ((PowerOfTwo) - 1)) == 0)

#define VADDR_PERVASIVE2_REG	0x280E2000
#define VADDR_VENEZIA_SPRAM		0x28100000
#define VADDR_VENEZIA_IMAGE		0x28200000
#define VADDR_VENEZIA_VIP		0x28600000

#define PADDR_VENEZIA_IMAGE		0x40800000

#define PADDR_VENEZIA_SPRAM		0x1F840000
#define VENEZIA_SPRAM_MAP_SIZE	0x20000

#define VIP_IMAGE_MEMSIZE		0x100000
#define VENEZIA_IMAGE_MEMSIZE	0x400000
#define SPRAM_MEMSIZE			0x2500000

#define SPRAM_USE_OFFSET		0x1400

#define INJECT_CODE_BASE_OFFSET	0xEAE70

#define COMM_HEAP_SIZE			512
#define COMM_HEAP_OFFSET		256

#define THUNK_CMD_ID			8
#define THUNK_PTR_INJECT_ADDR	0xEADF0
#define THUNK_PTR_INJECT_DST	0x8EAE70

#define VENEZIA_STATE_READY			0x8
#define VENEZIA_STATE_POWERED_DOWN	0x10000
#define VENEZIA_STATE_SUSPENDED		0x80000

// Venezia SPRAM layout
#define SPRAM_BOOT_STATE_OFFSET				0x0000
#define SPRAM_RPC_SLOTS_OFFSET				0x0400
#define SPRAM_RPC_SLOT_SIZE					0x100

// RPC argument slot 9 is unused by both the ARM (channels 0-7 normal, 8 debug) and the firmware (slots 0-8)
#define SPRAM_VTHREAD_RESOURCE_HOLDER_OFFSET	(SPRAM_RPC_SLOTS_OFFSET + 9 * SPRAM_RPC_SLOT_SIZE)

// RPC argument slots 10-15: slot 10 holds the exec payload descriptor { paddr, size }, slots 11-15 the payload
#define SPRAM_EXEC_DESCRIPTOR_OFFSET			(SPRAM_RPC_SLOTS_OFFSET + 10 * SPRAM_RPC_SLOT_SIZE)
#define SPRAM_EXEC_SCRATCH_OFFSET				(SPRAM_RPC_SLOTS_OFFSET + 11 * SPRAM_RPC_SLOT_SIZE)
#define SPRAM_EXEC_SCRATCH_SIZE					(5 * SPRAM_RPC_SLOT_SIZE)

// RPC ids at and above this are the wrapper's internal services (heaps, public memory, VThread, power)
#define SCE_VENEZIA_RPC_INTERNAL_MIN			0x1F0

// Venezia RPC commands replayed after the cold boot
#define SCE_VENEZIA_RPC_VTHREAD_RESOURCE_CREATE	503
#define SCE_VENEZIA_RPC_VTHREAD_SET_CORES		505
#define SCE_VENEZIA_VTHREAD_CORES				6

// Venezia clock selector for 41 MHz
#define SCE_VENEZIA_CLOCK_SELECTOR_41MHZ		1

#define SCE_VENEZIA_EVENT_HANDLER_OFFSET					(0x8C | 1)
#define SCE_VENEZIA_GET_PROCESSOR_LOAD_OFFSET				(0x36EC | 1)
#define SCE_VENEZIA_RESUME_OFFSET							(0xAE4)
#define SCE_VENEZIA_LOAD_CONTEXT_OFFSET						(0x1CF8 | 1)
/* from Ghidra vnz_wrapper365.elf: _sceVeneziaLoadContext internals */
#define SCE_VENEZIA_ENABLE_MAILBOX_INTERRUPTS_OFFSET		(0x1E54 | 1)
#define SCE_VENEZIA_INIT_RPC_MEMORY_OFFSET				(0x1F64 | 1)

#define SCE_CODEC_ENGINE_ALLOC_MEMORY_FROM_UNMAP_MEMBLOCK_OFFSET	(0x161FC | 1)
#define SCE_CODEC_ENGINE_FREE_MEMORY_FROM_UNMAP_MEMBLOCK_OFFSET		(0x162FC | 1)
#define SCE_AVCODEC_MAP_MEMORY_TO_VENEZIA_OFFSET					(0x89C0 | 1)

// Venezia image memblock (g_veneziaBootMemory) and exec clock frequency: segment 1
#define G_VENEZIA_BOOT_MEMORY_IMAGE_BLOCK_OFFSET			0x3F4
#define G_VENEZIA_EXEC_CLOCK_FREQUENCY_OFFSET				0xBC
#define G_VENEZIA_BOOT_MEMORY_REGISTER_BASE_OFFSET			0x408

// NIDs for the export hook of sceCodecEngineDsp0GetThreadExecGroup()
#define SCE_CODEC_ENGINE_WRAPPER_LIBRARY_NID				0x51593F20
#define SCE_CODEC_ENGINE_DSP0_GET_THREAD_EXEC_GROUP_NID		0x6A1184EA

#define SCE_KERNEL_STRING_IN(_ptr, _user, _size) do {				        \
	if ((_user) != NULL) {						                            \
		(_ptr) = alloca(_size);			                        \
		ret = sceKernelStrncpyFromUser((_ptr), (_user), (_size));	        \
		if (ret < 0)						                                \
			return ret;					                                    \
		if (ret == (_size) && ((signed char *)(_ptr))[(_size) - 1] != 0)	\
			return SCE_KERNEL_ERROR_NO_MEMORY;		                        \
	}								                                        \
} while (0)

#endif /* _VVNZRUNNER_COMMON_H */
