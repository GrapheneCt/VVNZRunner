#include <stdlib.h>
#include <scetypes.h>
#include <stddef.h>
#include <kernel.h>

#include "common.h"
#include "memory.h"

static int _vnzBridgeIsAligned(void *vaddr, unsigned int size)
{
	return vaddr != NULL && size != 0 && (((unsigned int)vaddr & 0xff) == 0) && ((size & 0xff) == 0);
}

int vnzBridgeMapMemory(void *vaddr, unsigned int size, void **vnzPaddr, int isVnzWritable)
{
	void *res = 0;
	int ret = 0;

	if (vnzPaddr == NULL || !_vnzBridgeIsAligned(vaddr, size))
	{
		return SCE_ERROR_ERRNO_EINVAL;
	}

	if (isVnzWritable)
	{
		ret = _sceAvcodecMapMemoryToVenezia(&res, vaddr, size, SCE_KERNEL_MEMORY_REF_PERM_KERN_W, 2, 1);
	}
	else
	{
		ret = _sceAvcodecMapMemoryToVenezia(&res, vaddr, size, SCE_KERNEL_MEMORY_REF_PERM_KERN_R, 1, 1);
	}

	if (ret == SCE_OK)
	{
		sceKernelCopyToUser(vnzPaddr, &res, 4);
	}

	return ret;
}

int vnzBridgeUnmapMemory(void *vaddr, unsigned int size, int isVnzWritable)
{
	unsigned int va = (unsigned int)vaddr;
	unsigned int rangeBase = va & 0xffffff00;
	unsigned int rangeSize = ((va & 0xff) + size + 0xff) & 0xffffff00;
	int ret = 0;

	if (!_vnzBridgeIsAligned(vaddr, size))
	{
		return SCE_ERROR_ERRNO_EINVAL;
	}

	if (isVnzWritable)
	{
		sceKernelCpuDcacheAndL2InvalidateRange((const void *)rangeBase, ((va + 0xff) - rangeBase + size) & 0xffffff00);
		ret = sceKernelMemRangeReleaseWithPerm(SCE_KERNEL_MEMORY_REF_PERM_KERN_W, (void *)rangeBase, rangeSize);
	}
	else
	{
		ret = sceKernelMemRangeReleaseWithPerm(SCE_KERNEL_MEMORY_REF_PERM_KERN_R, (void *)rangeBase, rangeSize);
	}

	return ret;
}

int vnzBridgeMemcpyToSpram(void *src, unsigned int size, unsigned int spramOffset)
{
	if ((spramOffset + size) > SPRAM_MEMSIZE)
	{
		return SCE_ERROR_ERRNO_ERANGE;
	}

	return sceKernelCopyFromUser(VADDR_VENEZIA_SPRAM + spramOffset, src, size);
}

int vnzBridgeMemcpyFromSpram(void *dst, unsigned int size, unsigned int spramOffset)
{
	if ((spramOffset + size) > SPRAM_MEMSIZE)
	{
		return SCE_ERROR_ERRNO_ERANGE;
	}

	return sceKernelCopyToUser(dst, VADDR_VENEZIA_SPRAM + spramOffset, size);
}

int vnzBridgeGetSpramValue(unsigned int offset)
{
	if (offset > (SPRAM_MEMSIZE - sizeof(unsigned int)))
	{
		return SCE_ERROR_ERRNO_ERANGE;
	}

	int value = *(int *)(VADDR_VENEZIA_SPRAM + offset);

	return value;
}
