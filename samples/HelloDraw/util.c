#include <kernel.h>
#include <stddef.h>

#define ALIGN(x, a)	(((x) + ((a) - 1)) & ~((a) - 1))

int freeCdramMemblock(void *vaddr)
{
	if (!vaddr)
	{
		return SCE_ERROR_ERRNO_EINVAL;
	}

	SceUID mbId = sceKernelFindMemBlockByAddr(vaddr, 0);
	sceKernelFreeMemBlock(mbId);

	return SCE_OK;
}

void *allocCdramMemblock(unsigned int size)
{
	void *mem = NULL;

	SceUID workMemUID = sceKernelAllocMemBlock("SceVeneziaCdramMemory", SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW, ALIGN(size, SCE_KERNEL_256KiB), NULL);
	sceKernelGetMemBlockBase(workMemUID, &mem);

	return mem;
}