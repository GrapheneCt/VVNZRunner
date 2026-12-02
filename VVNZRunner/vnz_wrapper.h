/*
	Vita Development Suite Libraries
*/

#ifndef _VDSUITE_KERNEL_VNZ_WRAPPER_H
#define _VDSUITE_KERNEL_VNZ_WRAPPER_H

#include <stdint.h>
#include <scetypes.h>

#ifdef __cplusplus
extern "C" {
#endif

// One buffer an RPC transfers through the communication memory
typedef struct VeneziaRpcMemoryTransfer {
	int copyRequired;
	int nonContiguous;
	int communicationMemory;
	void *virtualBase;
	unsigned int physicalBase;
	SceSize size;
	SceSize allocationSize;
	unsigned int flags;
} VeneziaRpcMemoryTransfer;

typedef struct VeneziaMemoryOption {
	unsigned int flags;
	SceSize allocationSize;
	unsigned int reserved;
} VeneziaMemoryOption;

// Per-call RPC state handed to the pack and unpack callbacks
typedef struct VeneziaRpcThunk {
	unsigned int channel;
	unsigned int allocationCount;
	int packing;
	VeneziaRpcMemoryTransfer memories[16];
} VeneziaRpcThunk;

typedef int (*VeneziaRpcPack)(VeneziaRpcThunk *thunk, const unsigned int *input, unsigned int *packed);
typedef void (*VeneziaRpcUnpack)(VeneziaRpcThunk *thunk);

int sceCodecEngineRpcCallGenericThunk(unsigned int command, const unsigned int *input, VeneziaRpcPack pack, VeneziaRpcUnpack unpack);
int sceCodecEngineRpcCallGenericThunk2(unsigned int command, unsigned int argument0,
	unsigned int argument1, unsigned int argument2, unsigned int argument3);
void *sceCodecEngineDsp0GetThreadExecGroup(unsigned int key);

int sceCodecEngineLockProcessSuspend();
int sceCodecEngineUnlockProcessSuspend();

int sceCodecEngineDsp0ConvertVirtualToPhysical(VeneziaRpcThunk *thunk, void *vaddr, unsigned int size, VeneziaMemoryOption *opt);
int sceCodecEngineDsp0ConvertPhysicalToVirtual(VeneziaRpcThunk *thunk);
int sceCodecEngineDsp0AllocCommunicationMemories(VeneziaRpcThunk *thunk);
int sceCodecEngineDsp0MemcpyChain(VeneziaRpcThunk *thunk);
int sceCodecEngineDsp0FreeCommunicationMemories(VeneziaRpcThunk *thunk);

#define SCE_VENEZIA_HEAP_IMAGE_0	0 // First allocation paddr = 0x40963900, heap size = 0x80600
#define SCE_VENEZIA_HEAP_IMAGE		1 // First allocation paddr = 0x40A45700, heap size = 0x1BAA00
#define SCE_VENEZIA_HEAP_VRAM		2 // First allocation paddr = 0x20000000, heap size = 0x8000100

void *sceCodecEngineHeapAlloc(unsigned int heapType, int size);  //guessed name
void sceCodecEngineHeapFree(unsigned int heapType, void *addr, int size); //guessed name

void *sceCodecEngineConvertVirtualToPhysicalForVenezia(void *vaddr); //guessed name
void *sceCodecEngineConvertPhysicalToVirtualForVenezia(void *paddr); //guessed name, used to convert return of sceVeneziaHeapAlloc()

int sceCodecEngineUnmapPAtoUserVA(SceUID pid, void *paddr, SceUIntVAddr *memory);
int sceCodecEngineUnmapUserVAtoPA(SceUID pid, SceUIntVAddr memory, void **paddr);

int sceCodecEngineUnmapKernelVAtoUserVA(SceUID pid, SceUIntVAddr kernelMemory, SceUIntVAddr *memory);
int sceCodecEngineUnmapUserVAtoKernelVA(SceUID pid, SceUIntVAddr memory, SceUIntVAddr *kernelMemory);

int sceCodecEngineRegisterUnmapMemory(SceUID pid, SceUIntVAddr memory, SceUInt32 size);
int sceCodecEngineUnregisterUnmapMemory(SceUID pid, SceUIntVAddr memory, SceUInt32 size);

void *sceCodecEngineOpenPublicMemory(void *paddr, SceUInt32 size); //calls Venezia function, see vnz/memory.h
void *sceCodecEngineClosePublicMemory(void *vnzVaddr, SceUInt32 size); //calls Venezia function, see vnz/memory.h

#ifdef __cplusplus
}
#endif

#endif /* _VDSUITE_KERNEL_VNZ_WRAPPER_H */
