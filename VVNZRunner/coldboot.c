#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <scetypes.h>
#include <fios2/fios2_types.h>
#include <fios2.h>
#include <kernel.h>
#include <kernel/sysmem.h>
#include <kernel/sysmem/memblock.h>
#include <taihen.h>

#include "common.h"
#include "coldboot.h"
#include "vnz_wrapper.h"

// The MeP crash record lives at VNZ_KERNEL_MEMORY_CRASH inside the image memblock
// (the SceVenezia image block maps physical PADDR_VENEZIA_IMAGE).
#define VNZ_CRASH_RECORD_OFFSET		(0x40957000 - PADDR_VENEZIA_IMAGE)
#define VNZ_CRASH_RECORD_MAGIC		0xDEAD0001
#define VNZ_CRASH_HEADER_SIZE		0x20
#define VNZ_CRASH_CORE_SIZE			0xE0
#define VNZ_CRASH_CORES				8

// Pervasive2 register page
typedef struct ScePervasive2Registers {
	unsigned char reserved0[0x300];
	volatile unsigned int mappingControl;
	volatile unsigned int kernelStart;
	volatile unsigned int imageStart;
	volatile unsigned int imageEnd;
	volatile unsigned int kernelEnd;
	unsigned char reserved1[0x6C];
	volatile unsigned int imagePhysicalBase;
	unsigned char reserved2[0xC];
	struct {
		volatile unsigned int regionStart;
		volatile unsigned int regionLimit;
		volatile unsigned int translatedStart;
		volatile unsigned int translatedLimit;
	} windows[3];
	unsigned char reserved3[0x40];
	volatile unsigned int bootPhysicalBase;
	unsigned char reserved4[0xA04];
	volatile unsigned int interruptControl;
	unsigned char reserved5[0x38];
	volatile unsigned int bootControl;
	unsigned char reserved6[0x1B8];
} ScePervasive2Registers;

int ScePervasiveForDriver_FB01A2DD();
unsigned int scePervasiveVeneziaClockSelect(unsigned int value);
int ScePervasiveForDriver_A7E64C6F();
void sceKernelCpuDcacheAndL2WritebackInvalidateRange(const void *address, SceSize size);
int sceKernelL2cacheClean(void);
int scePowerSetVeneziaClockFrequency(int frequency);
int sceSblFwLoaderSetPath(const char *path, int flags);
int sceSblFwLoaderLoad(int type, void *dst, SceSize size, SceSize *loaded);
int sceSblFwLoaderClose();

// Imported from the module
static int (*_sceVeneziaLoadContext)() = NULL;
static int (*_vnzEnableMailboxInterrupts)() = NULL;
static int (*_vnzInitRpcCommunicationMemory)() = NULL;
static SceUID *_vnzImageMemblock = NULL;
static void **_vnzBootRegisters = NULL;
static void **_vnzWrapperImageBase = NULL;
static void **_vnzRpcMemory = NULL;

static tai_hook_ref_t s_hookRef[2];

static char s_injectedImagePath[0x400];
static SceSize s_injectedImageSize = 0;
static void *s_vnzImageBase = NULL;
static SceSize s_vnzImageSize = 0;
static ScePervasive2Registers *s_vnzBootRegisterBase = NULL;

static unsigned int s_vnzKernelStart = 0;
static unsigned int s_vnzKernelEnd = 0;
static unsigned int s_vnzImageStart = 0;
static unsigned int s_vnzImageEnd = 0;

static unsigned int s_vthreadResource = 0;
static int s_injectionReady = 0;
static int s_coldBootArmed = 0;
static int s_coldBootSucceeded = 0;
static int s_coldBootFinished = 0;
static int s_imageTouched = 0;

static int _vnzColdBoot();

static inline unsigned int _vnzSpramRead(unsigned int offset)
{
	return *(volatile unsigned int *)(VADDR_VENEZIA_SPRAM + offset);
}

static inline void _vnzSpramWrite(unsigned int offset, unsigned int value)
{
	*(volatile unsigned int *)(VADDR_VENEZIA_SPRAM + offset) = value;
}

// Hooked _sceVeneziaResume(): a cold boot instead of a resume once armed
int _sceVeneziaResume_patched()
{
	int ret = 0;

	if (!s_coldBootArmed)
	{
		return TAI_NEXT(_sceVeneziaResume_patched, s_hookRef[0]);
	}

	s_coldBootArmed = 0;
	s_coldBootSucceeded = 0;

	sceDebugPrintf("[VVNZRunner] Cold booting the image\n");

	// re-enable the Venezia mailbox interrupts and recreate the SPRAM RPC heap
	// A cold boot must not restore the saved SPRAM context. Do just the two
	// initialisations _sceVeneziaLoadContext would do before the memcpy:
	// enable the Venezia mailbox interrupts and recreate the RPC comm memory.
	ret = 0;

	if (_vnzEnableMailboxInterrupts != NULL)
	{
		ret = _vnzEnableMailboxInterrupts();
	}

	if (ret >= 0 && _vnzInitRpcCommunicationMemory != NULL)
	{
		ret = _vnzInitRpcCommunicationMemory();
	}

	sceDebugPrintf("[VVNZRunner] Mailbox/RPC init done (0x%08X)\n", ret);

	ret = _vnzColdBoot();
	if (ret < 0)
	{
		sceDebugPrintf("[VVNZRunner] Cold boot failed: 0x%08X\n", ret);
		return 0;
	}

	sceDebugPrintf("[VVNZRunner] Cold boot success, returning to resume\n");

	s_coldBootSucceeded = 1;

	return 0;
}

// Hooked sceCodecEngineDsp0GetThreadExecGroup(): the resource recreated after the cold boot
int _sceCodecEngineDsp0GetThreadExecGroup_patched(unsigned int thread)
{
	if (s_vthreadResource != 0 && thread == 0)
	{
		return (int)s_vthreadResource;
	}

	return TAI_NEXT(_sceCodecEngineDsp0GetThreadExecGroup_patched, s_hookRef[1], thread);
}

#define VNZ_CRASH_DUMP_PATH_SIZE	0x40
#define VNZ_CRASH_DUMP_LINE_SIZE	0x200

typedef struct _VnzCrashDump {
	int toFile;
	SceUID fd;
	char path[VNZ_CRASH_DUMP_PATH_SIZE];
} _VnzCrashDump;

static int s_crashDumpFile = 0;
static unsigned int s_crashDumpSerial = 0;

void _vnzSetCrashDumpFile(int enabled)
{
	s_crashDumpFile = enabled != 0;
}

static char *_vnzCrashAppendChar(char *cursor, char *end, char value)
{
	if (cursor < end)
	{
		*cursor++ = value;
	}

	return cursor;
}

static char *_vnzCrashAppendString(char *cursor, char *end, const char *text)
{
	while (*text != '\0')
	{
		cursor = _vnzCrashAppendChar(cursor, end, *text++);
	}

	return cursor;
}

static char *_vnzCrashAppendHex8(char *cursor, char *end, unsigned int value)
{
	static const char digits[] = "0123456789ABCDEF";
	int shift;

	for (shift = 28; shift >= 0; shift -= 4)
	{
		cursor = _vnzCrashAppendChar(cursor, end, digits[(value >> shift) & 0xF]);
	}

	return cursor;
}

static char *_vnzCrashAppendUnsigned(char *cursor, char *end, unsigned int value)
{
	char digits[10];
	int count = 0;

	do
	{
		digits[count++] = (char)('0' + value % 10);
		value /= 10;
	} while (value != 0);

	while (count > 0)
	{
		cursor = _vnzCrashAppendChar(cursor, end, digits[--count]);
	}

	return cursor;
}

static void _vnzCrashDumpWrite(_VnzCrashDump *dump, char *buffer, char *cursor, char *end)
{
	*cursor = '\0';

	if (dump->toFile)
	{
		if (dump->fd >= 0)
		{
			sceIoWrite(dump->fd, buffer, (SceSize)(cursor - buffer));
		}
	}
	else
	{
		sceDebugPrintf("%s", buffer);
	}
}

static void _vnzCrashDumpOpen(_VnzCrashDump *dump)
{
	const char *prefix = "ux0:data/vnz-crashdump-";
	const char *suffix = ".txt";
	char *cursor = dump->path;
	char *end = dump->path + sizeof(dump->path) - 1;
	unsigned int id;

	dump->fd = -1;
	id = (unsigned int)sceKernelGetSystemTimeWide();
	id ^= s_crashDumpSerial++ * 0x9E3779B9u;

	cursor = _vnzCrashAppendString(cursor, end, prefix);
	cursor = _vnzCrashAppendHex8(cursor, end, id);
	cursor = _vnzCrashAppendString(cursor, end, suffix);
	*cursor = '\0';

	dump->fd = sceIoOpen(dump->path, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
	if (dump->fd < 0)
	{
		sceDebugPrintf("[VVNZRunner] Crash dump file open failed: 0x%08X\n", dump->fd);
		dump->toFile = 0;
	}
	else
	{
		sceDebugPrintf("[VVNZRunner] Crash dump: %s\n", dump->path);
	}
}

void _vnzDumpCrashRecord(void)
{
	const uint8_t *base = (const uint8_t *)s_vnzImageBase;
	const volatile uint32_t *record;
	_VnzCrashDump dump;
	uint32_t magic;
	int i;

	if (base == NULL)
	{
		return;
	}

	dump.toFile = s_crashDumpFile != 0;
	dump.fd = -1;
	dump.path[0] = '\0';
	if (dump.toFile)
	{
		_vnzCrashDumpOpen(&dump);
	}

	record = (const volatile uint32_t *)(base + VNZ_CRASH_RECORD_OFFSET);
	magic = record[0];

	{
		char buffer[VNZ_CRASH_DUMP_LINE_SIZE];
		char *end = buffer + sizeof(buffer) - 1;
		char *cursor = buffer;

		cursor = _vnzCrashAppendString(cursor, end, "[VVNZRunner] Crash record: magic=0x");
		cursor = _vnzCrashAppendHex8(cursor, end, magic);
		cursor = _vnzCrashAppendString(cursor, end, " version=");
		cursor = _vnzCrashAppendUnsigned(cursor, end, record[1]);
		cursor = _vnzCrashAppendString(cursor, end, " cores=");
		cursor = _vnzCrashAppendUnsigned(cursor, end, record[2]);
		cursor = _vnzCrashAppendString(cursor, end, " exception=");
		cursor = _vnzCrashAppendUnsigned(cursor, end, record[4]);
		cursor = _vnzCrashAppendString(cursor, end, "\n");
		_vnzCrashDumpWrite(&dump, buffer, cursor, end);
	}

	if (magic == VNZ_CRASH_RECORD_MAGIC)
	{
		int n;
		char buffer[VNZ_CRASH_DUMP_LINE_SIZE];
		char *end = buffer + sizeof(buffer) - 1;
		char *cursor = buffer;

		cursor = _vnzCrashAppendString(cursor, end, "[VVNZRunner] Crash PCs:");
		for (n = 0; n < 8; n++)
		{
			const volatile uint32_t *c = (const volatile uint32_t *)(base + VNZ_CRASH_RECORD_OFFSET + VNZ_CRASH_HEADER_SIZE + n * VNZ_CRASH_CORE_SIZE);

			cursor = _vnzCrashAppendChar(cursor, end, ' ');
			cursor = _vnzCrashAppendUnsigned(cursor, end, n);
			cursor = _vnzCrashAppendChar(cursor, end, ':');
			cursor = _vnzCrashAppendHex8(cursor, end, c[16 + 0]);
			cursor = _vnzCrashAppendChar(cursor, end, '/');
			cursor = _vnzCrashAppendHex8(cursor, end, c[0]);
		}
		cursor = _vnzCrashAppendString(cursor, end, "\n");
		_vnzCrashDumpWrite(&dump, buffer, cursor, end);
	}

	if (magic != VNZ_CRASH_RECORD_MAGIC)
	{
		if (dump.fd >= 0)
		{
			sceIoClose(dump.fd);
		}

		return;
	}

	{
		int n;
		for (n = 0; n < (int)VNZ_CRASH_CORES; n++)
		{
			const volatile uint32_t *c = (const volatile uint32_t *)(base + VNZ_CRASH_RECORD_OFFSET + VNZ_CRASH_HEADER_SIZE + n * VNZ_CRASH_CORE_SIZE);
			char buffer[VNZ_CRASH_DUMP_LINE_SIZE];
			char *end = buffer + sizeof(buffer) - 1;
			char *cursor = buffer;

			cursor = _vnzCrashAppendString(cursor, end, "[VVNZRunner] Core");
			cursor = _vnzCrashAppendUnsigned(cursor, end, n);
			cursor = _vnzCrashAppendString(cursor, end, " regs:");
			for (i = 0; i < 16; i++)
			{
				cursor = _vnzCrashAppendChar(cursor, end, ' ');
				cursor = _vnzCrashAppendHex8(cursor, end, c[i]);
			}
			cursor = _vnzCrashAppendString(cursor, end, "\n");
			_vnzCrashDumpWrite(&dump, buffer, cursor, end);

			cursor = buffer;
			cursor = _vnzCrashAppendString(cursor, end, "[VVNZRunner] Core");
			cursor = _vnzCrashAppendUnsigned(cursor, end, n);
			cursor = _vnzCrashAppendString(cursor, end, " ctrl: PC=");
			cursor = _vnzCrashAppendHex8(cursor, end, c[16 + 0]);
			cursor = _vnzCrashAppendString(cursor, end, " PSW=");
			cursor = _vnzCrashAppendHex8(cursor, end, c[16 + 16]);
			cursor = _vnzCrashAppendString(cursor, end, " EPC=");
			cursor = _vnzCrashAppendHex8(cursor, end, c[16 + 19]);
			cursor = _vnzCrashAppendString(cursor, end, " EXC=");
			cursor = _vnzCrashAppendHex8(cursor, end, c[16 + 20]);
			cursor = _vnzCrashAppendString(cursor, end, " NPC=");
			cursor = _vnzCrashAppendHex8(cursor, end, c[16 + 23]);
			cursor = _vnzCrashAppendString(cursor, end, "\n");
			_vnzCrashDumpWrite(&dump, buffer, cursor, end);
		}
	}

	if (dump.fd >= 0)
	{
		sceIoClose(dump.fd);
	}
}

static int _vnzColdBoot()
{
	ScePervasive2Registers *regs = s_vnzBootRegisterBase;
	uint32_t alignedBase = PADDR_VENEZIA_IMAGE & 0xFF800000;
	int ret = -1;
	int i = 0;

	sceDebugPrintf("[VVNZRunner] Pre-boot SPRAM=0x%08X image=%p size=0x%08X\n", _vnzSpramRead(SPRAM_BOOT_STATE_OFFSET), s_vnzImageBase, (unsigned int)s_vnzImageSize);
	if (_vnzWrapperImageBase != NULL && _vnzRpcMemory != NULL)
	{
		void *wrapperImage = *_vnzWrapperImageBase;
		void *rpc = *_vnzRpcMemory;
		sceDebugPrintf("[VVNZRunner] Wrapper VAs: image=%p rpc=%p rpcState=0x%08X\n", wrapperImage, rpc, rpc != NULL ? *(volatile unsigned int *)rpc : 0);
	}

	// what _sceVeneziaStartEntryPhase2() does before the boot
	scePowerSetVeneziaClockFrequency(166);

	// what _sceVeneziaBootPhase2() does
	ScePervasiveForDriver_FB01A2DD();
	regs->mappingControl = 0x1d001000;
	regs->kernelStart = s_vnzKernelStart;
	regs->imageStart = s_vnzImageStart;
	regs->imageEnd = s_vnzImageEnd;
	regs->kernelEnd = s_vnzKernelEnd;
	regs->imagePhysicalBase = alignedBase;
	regs->windows[0].regionStart = 0x1e000000;
	regs->windows[0].regionLimit = 0x20000000;
	regs->windows[0].translatedStart = 0x22000000;
	regs->windows[0].translatedLimit = PADDR_VENEZIA_IMAGE & 0xfe000000;
	regs->windows[1].regionStart = 0x18000000;
	regs->windows[1].regionLimit = 0x20000000;
	regs->windows[1].translatedStart = PADDR_VENEZIA_IMAGE & 0xf8000000;
	regs->windows[1].translatedLimit = (PADDR_VENEZIA_IMAGE + 0x08000000) & 0xf8000000;
	regs->windows[2].regionStart = 0x1e000000;
	regs->windows[2].regionLimit = 0x20000000;
	regs->windows[2].translatedStart = 0x22000000;
	regs->windows[2].translatedLimit = PADDR_VENEZIA_IMAGE & 0xfe000000;
	regs->bootPhysicalBase = alignedBase;
	regs->interruptControl = 0xffff0000;
	regs->bootControl = 1;

	// Sony's _sceVeneziaBootPhase2 programs bootControl=1, then loads the image
	// through the SBL loader and only then releases the cores. Reload the
	// pristine image here, then overlay the caller's image in the same order.
	if (s_injectedImagePath[0] != '\0' && s_injectedImageSize != 0)
	{
		SceSize loadedSize = 0;
		SceUID fd;
		int read;

		ret = sceSblFwLoaderSetPath("os0:kd/vnzimg.skprx", 0);
		if (ret < 0)
		{
			sceDebugPrintf("[VVNZRunner] Boot loader path failed: 0x%08X\n", ret);
			return ret;
		}

		ret = sceSblFwLoaderLoad(1, s_vnzImageBase, VENEZIA_IMAGE_MEMSIZE, &loadedSize);
		sceSblFwLoaderClose();
		if (ret < 0)
		{
			sceDebugPrintf("[VVNZRunner] Boot loader failed: 0x%08X\n", ret);
			return ret;
		}
		if (loadedSize == 0)
		{
			return SCE_ERROR_ERRNO_ENOEXEC;
		}
		s_vnzImageSize = loadedSize;

		fd = sceIoOpen(s_injectedImagePath, SCE_O_RDONLY, 0);
		if (fd < 0)
		{
			sceDebugPrintf("[VVNZRunner] Boot image reopen failed: 0x%08X\n", fd);
			return fd;
		}

		read = sceIoRead(fd, s_vnzImageBase, s_injectedImageSize);
		sceIoClose(fd);
		if (read != (int)s_injectedImageSize)
		{
			sceDebugPrintf("[VVNZRunner] Boot image re-read failed: 0x%08X\n", read);
			return SCE_ERROR_ERRNO_EIO;
		}

		sceDebugPrintf("[VVNZRunner] Boot loader: 0x%08X (image re-read)\n", ret);
	}
	else
	{
		sceDebugPrintf("[VVNZRunner] Boot loader skipped (no injected image path)\n");
	}

	// the ARM half of the handshake, the firmware answers with VENEZIA_STATE_READY
	_vnzSpramWrite(SPRAM_BOOT_STATE_OFFSET, 1);

	sceKernelL2cacheClean();
	sceKernelCpuDcacheAndL2WritebackInvalidateRange(s_vnzImageBase, VENEZIA_IMAGE_MEMSIZE);

	(void)regs->interruptControl;
	__asm__ volatile("dsb sy");
	ScePervasiveForDriver_A7E64C6F();

	while (_vnzSpramRead(SPRAM_BOOT_STATE_OFFSET) != VENEZIA_STATE_READY)
	{
		if (i++ > 500)
		{
			sceDebugPrintf("[VVNZRunner] Cold boot timeout: 0x%08X\n", _vnzSpramRead(SPRAM_BOOT_STATE_OFFSET));

			if (_vnzRpcMemory != NULL && *_vnzRpcMemory != NULL)
			{
				sceDebugPrintf("[VVNZRunner] Wrapper state: 0x%08X (fixed read 0x%08X)\n", *(volatile unsigned int *)*_vnzRpcMemory, _vnzSpramRead(SPRAM_BOOT_STATE_OFFSET));
			}

			_vnzDumpCrashRecord();

			return SCE_ERROR_ERRNO_ETIMEDOUT;
		}

		sceKernelDelayThread(10 * 1000);
	}

	// what _sceVeneziaStartEntryPhase2() does after a successful boot
	scePervasiveVeneziaClockSelect(SCE_VENEZIA_CLOCK_SELECTOR_41MHZ);

	sceDebugPrintf("[VVNZRunner] Cold boot done\n");

	return SCE_OK;
}

int _vnzColdBootModuleStart(SceUID modid)
{
	int ret = 0;

	module_get_offset(KERNEL_PID, modid, 0, SCE_VENEZIA_LOAD_CONTEXT_OFFSET, (uintptr_t *)&_sceVeneziaLoadContext);
	module_get_offset(KERNEL_PID, modid, 0, SCE_VENEZIA_ENABLE_MAILBOX_INTERRUPTS_OFFSET, (uintptr_t *)&_vnzEnableMailboxInterrupts);
	module_get_offset(KERNEL_PID, modid, 0, SCE_VENEZIA_INIT_RPC_MEMORY_OFFSET, (uintptr_t *)&_vnzInitRpcCommunicationMemory);
	module_get_offset(KERNEL_PID, modid, 1, G_VENEZIA_BOOT_MEMORY_IMAGE_BLOCK_OFFSET, (uintptr_t *)&_vnzImageMemblock);
	module_get_offset(KERNEL_PID, modid, 1, G_VENEZIA_BOOT_MEMORY_REGISTER_BASE_OFFSET, (uintptr_t *)&_vnzBootRegisters);
	module_get_offset(KERNEL_PID, modid, 1, 0x3FC, (uintptr_t *)&_vnzWrapperImageBase);
	module_get_offset(KERNEL_PID, modid, 1, 0x414, (uintptr_t *)&_vnzRpcMemory);

	s_vnzBootRegisterBase = *_vnzBootRegisters;

	ret = sceKernelGetMemBlockBase(*_vnzImageMemblock, &s_vnzImageBase);
	if (ret < 0)
	{
		return ret;
	}

	taiHookFunctionOffsetForKernel(KERNEL_PID, &s_hookRef[0], modid, 0, SCE_VENEZIA_RESUME_OFFSET, 1, _sceVeneziaResume_patched);
	taiHookFunctionExportForKernel(KERNEL_PID, &s_hookRef[1], "SceCodecEngineWrapper", SCE_CODEC_ENGINE_WRAPPER_LIBRARY_NID, SCE_CODEC_ENGINE_DSP0_GET_THREAD_EXEC_GROUP_NID, _sceCodecEngineDsp0GetThreadExecGroup_patched);

	s_injectionReady = 1;

	return SCE_OK;
}

int _vnzInjectionReady()
{
	return s_injectionReady;
}

void _vnzCacheBootRegisters()
{
	ScePervasive2Registers *regs = s_vnzBootRegisterBase;

	if (regs == NULL)
	{
		return;
	}

	s_vnzKernelStart = regs->kernelStart;
	s_vnzKernelEnd = regs->kernelEnd;
	s_vnzImageStart = regs->imageStart;
	s_vnzImageEnd = regs->imageEnd;

	sceDebugPrintf("[VVNZRunner] Pervasive2: kernel 0x%08X-0x%08X image 0x%08X-0x%08X\n", s_vnzKernelStart, s_vnzKernelEnd, s_vnzImageStart, s_vnzImageEnd);
}

static int _vnzLoadPristineImage()
{
	SceSize loaded = 0;
	int32_t ret = 0;

	ret = sceSblFwLoaderSetPath("os0:kd/vnzimg.skprx", 0);
	if (ret < 0)
	{
		return ret;
	}

	// from here on the loader may write into the image memblock even if it fails
	s_imageTouched = 1;

	ret = sceSblFwLoaderLoad(1, s_vnzImageBase, VENEZIA_IMAGE_MEMSIZE, &loaded);
	sceSblFwLoaderClose();
	if (ret < 0)
	{
		return ret;
	}

	if (loaded == 0)
	{
		return SCE_ERROR_ERRNO_ENOEXEC;
	}

	s_vnzImageSize = loaded;
	s_imageTouched = 1;

	sceDebugPrintf("[VVNZRunner] Pristine image: 0x%08X bytes\n", loaded);

	return SCE_OK;
}

int _vnzPreparePristineImage()
{
	s_injectedImagePath[0] = '\0';
	s_injectedImageSize = 0;
	s_imageTouched = 0;

	if (!s_injectionReady)
	{
		return SCE_ERROR_ERRNO_EINVAL;
	}

	return _vnzLoadPristineImage();
}

void _vnzSetInjectedImagePath(const char *path)
{
	SceSize i = 0;

	if (path != NULL)
	{
		while (i + 1 < sizeof(s_injectedImagePath) && path[i] != '\0')
		{
			s_injectedImagePath[i] = path[i];
			i++;
		}
	}
	s_injectedImagePath[i] = '\0';
}
int _vnzPrepareImage(SceOff fileSize)
{
	s_imageTouched = 0;

	if (!s_injectionReady)
	{
		return SCE_ERROR_ERRNO_EINVAL;
	}

	if (fileSize <= 0 || fileSize > (SceOff)VENEZIA_IMAGE_MEMSIZE)
	{
		return SCE_ERROR_ERRNO_E2BIG;
	}

	s_injectedImageSize = (SceSize)fileSize;

	return SCE_OK;
}

int _vnzImageTouched()
{
	return s_imageTouched;
}

void _vnzArmColdBoot()
{
	s_coldBootFinished = 0;
	s_coldBootArmed = 1;
}

int _vnzColdBootSucceeded()
{
	return s_coldBootSucceeded;
}

int _vnzFinishColdBoot()
{
	unsigned int resource = 0;
	int ret = 0;

	if (s_coldBootFinished)
		return SCE_OK;
	if (!s_coldBootSucceeded)
	{
		return SCE_ERROR_ERRNO_EFAULT;
	}

	// Recreate the VThread resource (RPC 503/505)

	_vnzSpramWrite(SPRAM_VTHREAD_RESOURCE_HOLDER_OFFSET, 0);
	sceDebugPrintf("[VVNZRunner] RPC 503 begin\n");
	ret = sceCodecEngineRpcCallGenericThunk2(SCE_VENEZIA_RPC_VTHREAD_RESOURCE_CREATE, PADDR_VENEZIA_SPRAM + SPRAM_VTHREAD_RESOURCE_HOLDER_OFFSET, 0, 0, 0);
	sceDebugPrintf("[VVNZRunner] RPC 503 done 0x%08X\n", ret);
	if (ret < 0)
	{
		sceDebugPrintf("[VVNZRunner] RPC 503 failed: 0x%08X\n", ret);
		return SCE_ERROR_ERRNO_EFAULT;
	}

	resource = _vnzSpramRead(SPRAM_VTHREAD_RESOURCE_HOLDER_OFFSET);
	if (resource != 0)
	{
		s_vthreadResource = resource;
	}

	sceDebugPrintf("[VVNZRunner] VThread resource: 0x%08X\n", resource);

	sceDebugPrintf("[VVNZRunner] RPC 505 begin\n");
	ret = sceCodecEngineRpcCallGenericThunk2(SCE_VENEZIA_RPC_VTHREAD_SET_CORES, SCE_VENEZIA_VTHREAD_CORES, 0, 0, 0);
	sceDebugPrintf("[VVNZRunner] RPC 505 done 0x%08X\n", ret);
	if (ret < 0)
	{
		sceDebugPrintf("[VVNZRunner] RPC 505 failed: 0x%08X\n", ret);
		return SCE_ERROR_ERRNO_EFAULT;
	}

	s_coldBootFinished = 1;
	return SCE_OK;
}
