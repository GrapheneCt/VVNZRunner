#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <alloca.h>
#include <scetypes.h>
#include <fios2/fios2_types.h>
#include <fios2.h>
#include <kernel.h>
#include <kernel/proc_event.h>
#include <taihen.h>

#include "common.h"
#include "codec_engine_bridge.h"
#include "coldboot.h"
#include "memory.h"
#include "vnz_wrapper.h"
#include "include/vvnzrunner.h"

#define VNZ_BRIDGE_EXEC_TIMEOUT_DEFAULT_MS	5000
#define VNZ_BRIDGE_EXEC_TIMEOUT_MAX_MS		600000

typedef struct _VnzBridgeExecContext {
	VnzBridgeExecParam *pParam;
	unsigned int execGroup;
	int error;
} _VnzBridgeExecContext;

int(*_sceVeneziaEventHandler)(int32_t phase, int32_t eventid);

// Imported from the module
static int *_vnzExecClockFrequency = NULL;

static SceUID s_registeredPid = SCE_UID_INVALID_UID;
static int targetExecClockFrequency = 166;
static char s_firmwarePath[0x400];
static char s_resolvedPath[0x400];

static volatile int s_bridgeExecActive = 0;
static volatile int s_bridgeExecStalled = 0;
static volatile unsigned int s_bridgeExecWaitedMs = 0;
static volatile unsigned int s_bridgeExecRpcId = 0;
static unsigned int s_bridgeExecTimeoutMs = VNZ_BRIDGE_EXEC_TIMEOUT_DEFAULT_MS;
static SceUID s_bridgeExecWatchdogUid = -1;

static int _vnzBridgeExecWatchdogThread(SceSize args, void *argp)
{
	while (1)
	{
		sceKernelDelayThread(100 * 1000);

		if (!s_bridgeExecActive)
		{
			s_bridgeExecWaitedMs = 0;
			continue;
		}
		if (s_bridgeExecTimeoutMs == 0)
		{
			continue;
		}

		s_bridgeExecWaitedMs += 100;

		if (!s_bridgeExecStalled && (s_bridgeExecWaitedMs >= s_bridgeExecTimeoutMs))
		{
			s_bridgeExecStalled = 1;
			sceDebugPrintf("[VVNZRunner] Bridge exec stall: rpc=0x%08X timeout=%ums\n", s_bridgeExecRpcId, s_bridgeExecTimeoutMs);
			_vnzDumpCrashRecord();
		}
	}

	return 0;
}

static void _vnzBridgeExecBegin(unsigned int rpcId)
{
	s_bridgeExecRpcId = rpcId;
	s_bridgeExecWaitedMs = 0;
	s_bridgeExecStalled = 0;
	s_bridgeExecActive = 1;
}

static void _vnzBridgeExecEnd(void)
{
	s_bridgeExecActive = 0;
}

int vnzBridgeSetDebugOption(VnzBridgeDebugOption option, unsigned int value)
{
	switch (option)
	{
	case VNZ_BRIDGE_DEBUG_OPTION_EXEC_TIMEOUT:
		if (value > VNZ_BRIDGE_EXEC_TIMEOUT_MAX_MS)
		{
			return SCE_ERROR_ERRNO_EINVAL;
		}

		s_bridgeExecTimeoutMs = value;
		return SCE_OK;

	case VNZ_BRIDGE_DEBUG_OPTION_CRASH_DUMP:
		if (value != VNZ_BRIDGE_CRASH_DUMP_STDOUT && value != VNZ_BRIDGE_CRASH_DUMP_FILE)
		{
			return SCE_ERROR_ERRNO_EINVAL;
		}

		_vnzSetCrashDumpFile(value == VNZ_BRIDGE_CRASH_DUMP_FILE ? 1 : 0);
		return SCE_OK;

	default:
		return SCE_ERROR_ERRNO_EINVAL;
	}
}

void _vnzResumeSystem()
{
	int ret = 0;

	sceDebugPrintf("[VVNZRunner] Resume event 0x1000E: begin\n");
	ret = _sceVeneziaEventHandler(1, 0x1000E);
	sceDebugPrintf("[VVNZRunner] Resume event 0x1000E: done 0x%08X\n", ret);
	if (_vnzColdBootSucceeded())
	{
		sceDebugPrintf("[VVNZRunner] Resume event 0x100000 skipped for cold boot\n");
	}
	else
	{
		sceDebugPrintf("[VVNZRunner] Resume event 0x100000: begin\n");
		ret = _sceVeneziaEventHandler(1, 0x100000);
		sceDebugPrintf("[VVNZRunner] Resume event 0x100000: done 0x%08X\n", ret);
	}
}

int _vnzSuspendSystem()
{
	int ret = 0;

	// Imitate system suspend
	_sceVeneziaEventHandler(0, 0x200);
	_sceVeneziaEventHandler(0, 0x401);
	if (_sceVeneziaEventHandler(0, 0x402) != SCE_OK)
	{
		sceDebugPrintf("[VVNZRunner] System could not be suspended, this should never happen!\n");
		return SCE_ERROR_ERRNO_EBUSY;
	}

	// Cache Pervasive2 while the wrapper's programming is still live
	_vnzCacheBootRegisters();

	ret = _sceVeneziaEventHandler(0, 0x400E);
	sceDebugPrintf("[VVNZRunner] Suspend event 0x400E: 0x%08X\n", ret);

	// Check if Venezia's response just in case
	if (*(volatile unsigned int *)VADDR_VENEZIA_SPRAM != VENEZIA_STATE_POWERED_DOWN)
	{
		_vnzResumeSystem();
		return SCE_ERROR_ERRNO_EBUSY;
	}

	return SCE_OK;
}

static int _vnzBridgeExecRpc(unsigned int rpcId, const unsigned int *arguments, int useCoreSuspend)
{
	int ret = 0;

	_vnzBridgeExecBegin(rpcId);
	if (useCoreSuspend)
	{
		ret = sceCodecEngineLockProcessSuspend();
		if (ret < 0)
		{
			_vnzBridgeExecEnd();
			return ret;
		}
	}

	ret = sceCodecEngineRpcCallGenericThunk2(rpcId, arguments[0], arguments[1], arguments[2], arguments[3]);

	if (useCoreSuspend)
	{
		sceCodecEngineUnlockProcessSuspend();
	}

	_vnzBridgeExecEnd();
	return ret;
}

// Publish the payload address and size for the firmware
static void _vnzBridgeExecWriteDescriptor(unsigned int paddr, unsigned int size)
{
	volatile unsigned int *descriptor = (volatile unsigned int *)(VADDR_VENEZIA_SPRAM + SPRAM_EXEC_DESCRIPTOR_OFFSET);

	descriptor[0] = paddr;
	descriptor[1] = size;
	descriptor[2] = 0;
	descriptor[3] = 0;

	__asm__ volatile("dsb sy");
}

// Pack callback of the PACK mode: allocate a communication memory, copy the user block there and
// publish its address; argument 0 is the DSP0 thread exec group, arguments 1..3 are the user arguments
static int _vnzBridgeExecPack(VeneziaRpcThunk *thunk, const unsigned int *input, unsigned int *packed)
{
	_VnzBridgeExecContext *context = (_VnzBridgeExecContext *)(uintptr_t)input[3];
	VnzBridgeExecParam *pParam = context->pParam;
	VeneziaRpcMemoryTransfer *transfer = &thunk->memories[0];
	unsigned int address = 0;
	int ret = 0;

	if (thunk->allocationCount != 0 || pParam->uargsz == 0)
	{
		context->error = SCE_ERROR_ERRNO_EINVAL;
		return context->error;
	}

	// what sceCodecEngineDsp0ConvertVirtualToPhysical() sets up for a buffer
	transfer->communicationMemory = 1;
	transfer->copyRequired = 0;
	transfer->nonContiguous = 1;
	transfer->virtualBase = pParam->uarg;
	transfer->physicalBase = 0;
	transfer->size = pParam->uargsz;
	transfer->allocationSize = pParam->uargsz;
	transfer->flags = 1;
	thunk->allocationCount = 1;

	ret = sceCodecEngineDsp0AllocCommunicationMemories(thunk);
	if (ret < 0)
	{
		context->error = ret;
		return ret;
	}

	address = VADDR_VENEZIA_SPRAM + (transfer->physicalBase - PADDR_VENEZIA_SPRAM);
	ret = sceKernelCopyFromUser((void *)address, (uintptr_t)pParam->uarg, pParam->uargsz);
	if (ret < 0)
	{
		context->error = ret;
		return ret;
	}

	_vnzBridgeExecWriteDescriptor(transfer->physicalBase, pParam->uargsz);

	packed[0] = context->execGroup;
	packed[1] = pParam->arg1;
	packed[2] = pParam->arg2;
	packed[3] = pParam->arg3;

	return SCE_OK;
}

// Unpack callback of the PACK mode: copy the block back and release the communication memory
static void _vnzBridgeExecUnpack(VeneziaRpcThunk *thunk)
{
	VeneziaRpcMemoryTransfer *transfer = &thunk->memories[0];
	unsigned int address = 0;

	if (thunk->allocationCount == 0 || transfer->physicalBase == 0)
	{
		return;
	}

	if (transfer->virtualBase != NULL && transfer->size != 0)
	{
		address = VADDR_VENEZIA_SPRAM + (transfer->physicalBase - PADDR_VENEZIA_SPRAM);
		sceKernelCopyToUser((uintptr_t)transfer->virtualBase, (void *)address, transfer->size);
	}

	sceCodecEngineDsp0FreeCommunicationMemories(thunk);
}

int vnzBridgeExecCore(VnzBridgeExecParam *pParam, int useCoreSuspend)
{
	unsigned int arguments[4] = { 0, 0, 0, 0 };
	unsigned int input[4] = { 0, 0, 0, 0 };
	VnzBridgeExecParam param;
	_VnzBridgeExecContext context;
	unsigned int address = 0;
	int copyResult = 0;
	int ret = 0;

	if (!_vnzInjectionReady() || pParam == NULL)
	{
		return SCE_ERROR_ERRNO_EINVAL;
	}

	ret = sceKernelCopyFromUser(&param, (uintptr_t)pParam, sizeof(param));
	if (ret < 0)
	{
		return ret;
	}

	// Lock out system service RPCs
	if (param.rpc >= VNZ_BRIDGE_EXEC_RPC_ID_MAX)
	{
		return SCE_ERROR_ERRNO_EPERM;
	}

	arguments[0] = (unsigned int)(uintptr_t)sceCodecEngineDsp0GetThreadExecGroup(0);
	arguments[1] = param.arg1;
	arguments[2] = param.arg2;
	arguments[3] = param.arg3;

	if (param.mode == VNZ_BRIDGE_EXEC_UARGS_MODE_NONE)
	{
		_vnzBridgeExecWriteDescriptor(0, 0);
		return _vnzBridgeExecRpc(param.rpc, arguments, useCoreSuspend);
	}
	else if (param.mode == VNZ_BRIDGE_EXEC_UARGS_MODE_SPRAM)
	{
		if (param.uarg == NULL || param.uargsz == 0)
		{
			return SCE_ERROR_ERRNO_EINVAL;
		}

		if (param.uargsz > SPRAM_EXEC_SCRATCH_SIZE)
		{
			return SCE_ERROR_ERRNO_E2BIG;
		}

		address = VADDR_VENEZIA_SPRAM + SPRAM_EXEC_SCRATCH_OFFSET;
		memset((void *)address, 0, SPRAM_EXEC_SCRATCH_SIZE);
		ret = sceKernelCopyFromUser((void *)address, (uintptr_t)param.uarg, param.uargsz);
		if (ret < 0)
		{
			return ret;
		}

		_vnzBridgeExecWriteDescriptor(PADDR_VENEZIA_SPRAM + SPRAM_EXEC_SCRATCH_OFFSET, param.uargsz);

		ret = _vnzBridgeExecRpc(param.rpc, arguments, useCoreSuspend);

		// Venezia may have written new data to the payload
		copyResult = sceKernelCopyToUser((uintptr_t)param.uarg, (void *)address, param.uargsz);
		if (ret < 0)
		{
			return ret;
		}

		return copyResult;
	}
	else if (param.mode == VNZ_BRIDGE_EXEC_UARGS_MODE_DMA)
	{
		if (param.uarg == NULL || param.uargsz == 0)
		{
			return SCE_ERROR_ERRNO_EINVAL;
		}

		if (param.uargsz > VNZ_BRIDGE_EXEC_UARGS_MODE_DMA_SIZE_LIMIT)
		{
			return SCE_ERROR_ERRNO_E2BIG;
		}

		context.pParam = &param;
		context.execGroup = (unsigned int)(uintptr_t)sceCodecEngineDsp0GetThreadExecGroup(0);
		context.error = SCE_OK;

		// the wrapper hands input[] to the pack callback, so the context travels there
		input[3] = (unsigned int)(uintptr_t)&context;

		// do not let the firmware see a stale descriptor if the pack fails
		_vnzBridgeExecWriteDescriptor(0, 0);

		_vnzBridgeExecBegin(param.rpc);
		if (useCoreSuspend)
		{
			ret = sceCodecEngineLockProcessSuspend();
			if (ret < 0)
			{
				_vnzBridgeExecEnd();
				return ret;
			}
		}

		ret = sceCodecEngineRpcCallGenericThunk(param.rpc, input, _vnzBridgeExecPack, _vnzBridgeExecUnpack);

		if (useCoreSuspend)
		{
			sceCodecEngineUnlockProcessSuspend();
		}
		_vnzBridgeExecEnd();

		if (context.error < 0)
		{
			return context.error;
		}

		return ret;
	}

	return SCE_ERROR_ERRNO_EINVAL;
}

int vnzBridgeExec(VnzBridgeExecParam *pParam)
{
	return vnzBridgeExecCore(pParam, 1);
}

int vnzBridgeExecNoSuspend(VnzBridgeExecParam *pParam)
{
	return vnzBridgeExecCore(pParam, 0);
}
int vnzLockProcessSuspend()
{
	return sceCodecEngineLockProcessSuspend();
}

int vnzUnlockProcessSuspend()
{
	return sceCodecEngineUnlockProcessSuspend();
}

int vnzBridgeGetVeneziaExecClockFrequency()
{
	return *_vnzExecClockFrequency;
}

int vnzBridgeSetVeneziaExecClockFrequency(int clock)
{
	if (clock == 0x6f || clock == 0x37 || clock == 0x53 || clock == 0x29 || clock == 0xde || clock == 0x14d || clock == 0xa6)
	{
		targetExecClockFrequency = clock;
		*_vnzExecClockFrequency = clock;
		return SCE_OK;
	}

	return SCE_ERROR_ERRNO_EINVAL;
}

int vnzBridgeInit(const char *firmwareFilePath)
{
	int32_t ret = 0;
	SceIoStat st;
	SceUID imfd;
	unsigned int state = 0;

	if (!firmwareFilePath)
	{
		return SCE_ERROR_ERRNO_EINVAL;
	}

	if (s_registeredPid != SCE_UID_INVALID_UID)
	{
		return SCE_ERROR_ERRNO_EALREADY;
	}

	SceUID pid = sceKernelGetProcessId();

	// Verify if anything actively uses Venezia - we can't inject while it is in use
	SceCodecEnginePmonProcessorLoadExt load;
	ret = _sceVeneziaGetProcessorLoad(&load);
	if (ret != SCE_OK)
	{
		return ret;
	}

	int32_t total = load.core0 + load.core1 + load.core2 + load.core3 + load.core4 + load.core5 + load.core6 + load.core7 + load.average + load.peak;
	if (total != 0)
	{
		return SCE_ERROR_ERRNO_EBUSY;
	}

	// Resolve the image path and open the file before the suspend (file I/O is known to work here).
	// Use static buffers: a 0x400 alloca copy plus a 0x400 result buffer would put an 0x8B8 frame
	// on the kernel stack before the SBL loader runs.
	ret = sceKernelStrncpyFromUser(s_firmwarePath, firmwareFilePath, sizeof(s_firmwarePath));
	if (ret < 0)
	{
		return ret;
	}
	if (ret == (int32_t)sizeof(s_firmwarePath) && s_firmwarePath[sizeof(s_firmwarePath) - 1] != '\0')
	{
		return SCE_KERNEL_ERROR_NO_MEMORY;
	}

	ret = sceFiosKernelOverlayResolveSync(pid, 0, s_firmwarePath, s_resolvedPath, sizeof(s_resolvedPath));
	if (ret != SCE_OK)
	{
		return ret;
	}

	sceDebugPrintf("[VVNZRunner] Image: %s\n", s_resolvedPath);
	_vnzSetInjectedImagePath(s_resolvedPath);

	imfd = sceIoOpen(s_resolvedPath, SCE_O_RDONLY, 0);
	if (imfd < 0)
	{
		return imfd;
	}

	ret = sceIoGetstatByFd(imfd, &st);
	if (ret != SCE_OK)
	{
		sceIoClose(imfd);
		return ret;
	}

	if (st.st_size <= 0 || st.st_size > VENEZIA_IMAGE_MEMSIZE)
	{
		sceIoClose(imfd);
		return SCE_ERROR_ERRNO_E2BIG;
	}

	sceDebugPrintf("[VVNZRunner] Image file: 0x%08X bytes\n", (unsigned int)st.st_size);

	state = __builtin_mrc(15, 0, 13, 0, 3);
	__builtin_mcr(15, 0, 13, 0, 3, state << 16);

	ret = _vnzSuspendSystem();
	if (ret != SCE_OK)
	{
		sceIoClose(imfd);
		__builtin_mcr(15, 0, 13, 0, 3, state);
		return ret;
	}

	ret = _vnzPrepareImage(st.st_size);
	sceIoClose(imfd);
	if (ret < 0)
	{
		// the image memblock may already be modified: a normal resume would cold boot the
		// firmware and wait forever for VENEZIA_STATE_SUSPENDED, so cold boot the pristine
		// image instead and report the preparation error afterwards
		sceDebugPrintf("[VVNZRunner] Image preparation failed: 0x%08X\n", ret);
		if (_vnzImageTouched())
		{
			_vnzArmColdBoot();
		}

		_vnzResumeSystem();
		__builtin_mcr(15, 0, 13, 0, 3, state);

		if (_vnzImageTouched())
		{
			if (!_vnzColdBootSucceeded())
			{
				return SCE_ERROR_ERRNO_ETIMEDOUT;
			}

			_vnzFinishColdBoot();
		}

		return ret;
	}

	_vnzArmColdBoot();

	_vnzResumeSystem();

	__builtin_mcr(15, 0, 13, 0, 3, state);

	if (!_vnzColdBootSucceeded())
	{
		return SCE_ERROR_ERRNO_ETIMEDOUT;
	}

	_vnzFinishColdBoot();

	s_registeredPid = pid;

	return SCE_OK;
}

int vnzBridgeTerm()
{
	int32_t ret = 0;
	unsigned int state = 0;

	if (s_registeredPid == SCE_UID_INVALID_UID)
	{
		return SCE_ERROR_ERRNO_EALREADY;
	}

	state = __builtin_mrc(15, 0, 13, 0, 3);
	__builtin_mcr(15, 0, 13, 0, 3, state << 16);

	ret = _vnzSuspendSystem();
	if (ret != SCE_OK)
	{
		__builtin_mcr(15, 0, 13, 0, 3, state);
		return ret;
	}

	ret = _vnzPreparePristineImage();
	if (ret < 0)
	{
		sceDebugPrintf("[VVNZRunner] Pristine image load failed: 0x%08X\n", ret);
		if (_vnzImageTouched())
		{
			_vnzArmColdBoot();
		}

		_vnzResumeSystem();
		__builtin_mcr(15, 0, 13, 0, 3, state);
		s_registeredPid = SCE_UID_INVALID_UID;

		if (_vnzImageTouched())
		{
			if (!_vnzColdBootSucceeded())
			{
				return SCE_ERROR_ERRNO_ETIMEDOUT;
			}

			_vnzFinishColdBoot();
		}

		return ret;
	}

	_vnzArmColdBoot();

	_vnzResumeSystem();

	__builtin_mcr(15, 0, 13, 0, 3, state);

	s_registeredPid = SCE_UID_INVALID_UID;

	if (!_vnzColdBootSucceeded())
	{
		return SCE_ERROR_ERRNO_ETIMEDOUT;
	}

	_vnzFinishColdBoot();

	return SCE_OK;
}

int procEvHandler(SceUID pid, int event_type, SceProcEventInvokeParam1 *a3, int a4)
{
	if (event_type == 0x1000)
	{
		if (s_registeredPid == pid && targetExecClockFrequency != 166)
		{
			*_vnzExecClockFrequency = 166;
		}
	}
	else if (event_type == 0x40000)
	{
		if (s_registeredPid == pid && targetExecClockFrequency != 166)
		{
			*_vnzExecClockFrequency = targetExecClockFrequency;
		}
	}

	return SCE_OK;
}

int procEvExitHandler(SceUID pid, SceProcEventInvokeParam1 *a2, int a3)
{
	if (s_registeredPid == pid)
	{
		if (targetExecClockFrequency != 166)
		{
			*_vnzExecClockFrequency = 166;
			targetExecClockFrequency = 166;
		}

		vnzBridgeTerm();
	}

	return SCE_OK;
}

int module_start(SceSize args, const void * argp)
{
	s_bridgeExecWatchdogUid = sceKernelCreateThread("VVNZRunnerBridgeWatchdog", _vnzBridgeExecWatchdogThread, SCE_KERNEL_COMMON_QUEUE_LOWEST_PRIORITY, SCE_KERNEL_4KiB, 0, 0, NULL);
	if (s_bridgeExecWatchdogUid >= 0)
	{
		sceKernelStartThread(s_bridgeExecWatchdogUid, 0, NULL);
	}

	tai_module_info_t info;
	memset(&info, 0, sizeof(tai_module_info_t));
	info.size = sizeof(tai_module_info_t);
	if (taiGetModuleInfoForKernel(KERNEL_PID, "SceCodecEngineWrapper", &info) < 0)
	{
		return SCE_KERNEL_START_SUCCESS;
	}

	module_get_offset(KERNEL_PID, info.modid, 0, SCE_VENEZIA_EVENT_HANDLER_OFFSET, (uintptr_t *)&_sceVeneziaEventHandler);
	module_get_offset(KERNEL_PID, info.modid, 0, SCE_VENEZIA_GET_PROCESSOR_LOAD_OFFSET, (uintptr_t *)&_sceVeneziaGetProcessorLoad);
	module_get_offset(KERNEL_PID, info.modid, 1, G_VENEZIA_EXEC_CLOCK_FREQUENCY_OFFSET, (uintptr_t *)&_vnzExecClockFrequency);
	module_get_offset(KERNEL_PID, info.modid, 0, SCE_CODEC_ENGINE_ALLOC_MEMORY_FROM_UNMAP_MEMBLOCK_OFFSET, (uintptr_t *)&_sceCodecEngineAllocMemoryFromUnmapMemBlock);
	module_get_offset(KERNEL_PID, info.modid, 0, SCE_CODEC_ENGINE_FREE_MEMORY_FROM_UNMAP_MEMBLOCK_OFFSET, (uintptr_t *)&_sceCodecEngineFreeMemoryFromUnmapMemBlock);

	if (_vnzColdBootModuleStart(info.modid) < 0)
	{
		return SCE_KERNEL_START_SUCCESS;
	}

	memset(&info, 0, sizeof(tai_module_info_t));
	info.size = sizeof(tai_module_info_t);
	if (taiGetModuleInfoForKernel(KERNEL_PID, "SceAvcodec", &info) < 0)
	{
		return SCE_KERNEL_START_SUCCESS;
	}

	module_get_offset(KERNEL_PID, info.modid, 0, SCE_AVCODEC_MAP_MEMORY_TO_VENEZIA_OFFSET, (uintptr_t *)&_sceAvcodecMapMemoryToVenezia);

	SceProcEventHandler handler;
	memset(&handler, 0, sizeof(SceProcEventHandler));
	handler.size = sizeof(SceProcEventHandler);
	handler.stop = procEvHandler;
	handler.start = procEvHandler;
	handler.exit = procEvExitHandler;
	handler.kill = procEvExitHandler;

	sceKernelRegisterProcEventHandler("VVNZRunnerProcEvHandler", &handler, 0);

	return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize args, const void * argp)
{
	if (s_bridgeExecWatchdogUid >= 0)
	{
		sceKernelExitDeleteThread(s_bridgeExecWatchdogUid);
		s_bridgeExecWatchdogUid = -1;
	}
	return SCE_KERNEL_STOP_SUCCESS;
}
