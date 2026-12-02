/*
 * The standard allocation functions on a caller-provided kernel heap.
 *
 * The heap is created with std_heap_create() (see <heap.h>): the application
 * passes a Venezia physical memory range it owns, and vnzHeapCreatePool()
 * turns it into a kernel pool heap.  The functions here take blocks from that
 * heap with vnzHeapAllocatePublic()/vnzHeapFreePublic(), so the pointers
 * returned to callers are public-window addresses (usable through the shared
 * L2 window).  The heap must be created before the first allocation and must
 * outlive every allocation made from it.
 *
 * Every block has a 16-byte header just before the pointer handed to the
 * caller (at the block start for malloc, at an aligned position inside the
 * block for aligned_alloc):
 *
 *     block -> [ VnzAllocation ][ user data ... ]
 *
 * The header keeps the kernel block pointer, the block size and alignment
 * passed to the kernel, and the size the caller requested (realloc copies
 * that much).  vnzHeapAllocatePublic() returns 0x40-aligned blocks and the
 * header is 16 bytes, so malloc() returns 16-byte aligned pointers.
 *
 * There is no fallback: while no heap is set (before std_heap_create(), or
 * after std_heap_delete()) allocation fails and the functions return NULL /
 * do nothing.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "api.h"

#include <alloc.h>

/* The kernel pool's natural block alignment (mode 0). */
#define VNZ_ALLOC_ALIGNMENT	0x40u

/* Refuse absurd aligned_alloc() requests instead of overflowing the size. */
#define VNZ_ALLOC_MAX_ALIGNMENT	0x10000000u

typedef struct VnzAllocation {
	void *block;		/* what vnzHeapAllocate() returned */
	uint32_t blockSize;	/* size passed to vnzHeapAllocate() */
	uint32_t requestedSize;	/* size the caller asked for */
	uint32_t alignment;	/* alignment passed to vnzHeapAllocate() */
} VnzAllocation;

#define VNZ_ALLOC_HEADER_SIZE	((uint32_t)sizeof(VnzAllocation))

/* On the 32-bit target the header is exactly 16 bytes, so malloc()'s results
   are 16-byte aligned.  (A 64-bit host test build has a larger header.) */
#if defined( __SIZEOF_POINTER__ ) && ( __SIZEOF_POINTER__ == 4 )
typedef char vnz_allocation_header_size_check[sizeof(VnzAllocation) == 16 ? 1 : -1];
#endif

static VnzKernelHeap *g_work_heap = NULL;

/* The WORK heap, or NULL while the application has not created it yet. */
static inline VnzKernelHeap *work_heap(void)
{
	return g_work_heap;
}

/* Take a block from the WORK heap, store the header, return the user pointer.
   alignment is 0 for the natural alignment or a power of two above 16. */
static void *allocate(size_t size, size_t alignment)
{
	VnzKernelHeap *heap;
	VnzAllocation *allocation;
	void *block;
	char *user;
	uint32_t extra;
	uint32_t total;

	if (alignment > VNZ_ALLOC_MAX_ALIGNMENT)
		return NULL;
	extra = (alignment > 16) ? (uint32_t)alignment : 0;
	if (size > (size_t)-1 - VNZ_ALLOC_HEADER_SIZE - extra)
		return NULL;
	total = VNZ_ALLOC_HEADER_SIZE + extra + (uint32_t)size;

	heap = work_heap();
	if (heap == NULL)
		return NULL;
	block = vnzHeapAllocatePublic(heap, total);
	if (block == NULL)
		return NULL;

	user = (char *)block + VNZ_ALLOC_HEADER_SIZE;
	if (alignment > 16) {
		uintptr_t address = ((uintptr_t)user + (uintptr_t)alignment - 1) &
			~(uintptr_t)(alignment - 1);
		user = (char *)address;
	}
	allocation = (VnzAllocation *)(user - VNZ_ALLOC_HEADER_SIZE);
	allocation->block = block;
	allocation->blockSize = total;
	allocation->requestedSize = (uint32_t)size;
	allocation->alignment = VNZ_ALLOC_ALIGNMENT;
	return user;
}

void *malloc(size_t size)
{
	return allocate(size, 0);
}

void *calloc(size_t nmemb, size_t size)
{
	void *memory;
	size_t total;

	if ((nmemb != 0) && (size > (size_t)-1 / nmemb))
		return NULL;
	total = nmemb * size;
	memory = allocate(total, 0);
	if (memory != NULL)
		memset(memory, 0, total);
	return memory;
}

void *realloc(void *memory, size_t size)
{
	VnzAllocation *allocation;
	void *result;
	size_t old_size;

	if (memory == NULL)
		return allocate(size, 0);
	if (size == 0) {
		free(memory);
		return NULL;
	}
	allocation = (VnzAllocation *)((char *)memory - VNZ_ALLOC_HEADER_SIZE);
	old_size = allocation->requestedSize;
	result = allocate(size, 0);
	if (result == NULL)
		return NULL;
	memcpy(result, memory, old_size < size ? old_size : size);
	free(memory);
	return result;
}

void free(void *memory)
{
	VnzAllocation *allocation;
	VnzKernelHeap *heap;

	if (memory == NULL)
		return;
	allocation = (VnzAllocation *)((char *)memory - VNZ_ALLOC_HEADER_SIZE);
	if (allocation->alignment != VNZ_ALLOC_ALIGNMENT)
		return;		/* not one of ours */
	heap = work_heap();
	if (heap == NULL)
		return;
	vnzHeapFreePublic(heap, allocation->block, allocation->blockSize);
}

void *aligned_alloc(size_t alignment, size_t size)
{
	if ((alignment == 0) || ((alignment & (alignment - 1)) != 0))
		return NULL;
	if (alignment <= 16)
		return allocate(size, 0);
	return allocate(size, alignment);
}

int32_t std_heap_create(void *base, unsigned int size)
{
	VnzKernelHeap *heap;

	if (base == NULL || size < 0x40)
		return -1;
	if (g_work_heap != NULL)
		return -1;
	heap = vnzHeapCreatePool((uint32_t)base, size);
	if (heap == NULL)
		return -1;
	g_work_heap = heap;
	return 0;
}

int32_t std_heap_delete(void)
{
	if (g_work_heap == NULL)
		return -1;
	vnzHeapDeletePool(g_work_heap);
	g_work_heap = NULL;
	return 0;
}
