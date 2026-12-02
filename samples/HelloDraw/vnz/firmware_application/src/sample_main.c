#include <stdio.h>
#include <stdlib.h>
#include <string_cop.h>

#include <uart.h>
#include <heap.h>

#include "application.h"
#include "sample_main.h"
#include "sce_font.h"
#include "../../../shared.h"

#define SPRAM_UNCACHED       0xF1840000
#define EXEC_DESCRIPTOR      (SPRAM_UNCACHED + 0xE00) // SPRAM address that ARM writes uarg uargsz to

#define RGBA8(r,g,b,a) ((((a)&0xFF)<<24) | (((b)&0xFF)<<16) | (((g)&0xFF)<<8) | (((r)&0xFF)<<0))

static int drawFont(void *addr, int x, int y, const char *string, unsigned int textColor, unsigned int bgColor)
{
	char ch;
	unsigned int *base;

	ch = *string++;
	while (0 != ch)
	{
		if (x + 32 >= FB_WIDTH)
		{
			return 0; // frame overflow
		}

		base = (unsigned int *)addr + x + y * FB_WIDTH;

		for (int i = 0; i < 16; i++)
		{
			for (int j = 0; j < 8; j++)
			{
				if ((sce_font_data[(unsigned int)ch * 16 + i] & (1 << j)))
				{
					base[j] = textColor;
				}
				else
				{
					base[j] = bgColor;
				}
			}

			base += FB_WIDTH;
		}

		x += 8;

		ch = *string++;
	}

	return 0;
}

static void renderJob(uint32_t argument, uint32_t index, uint32_t threads, uint32_t flag)
{
	VnzMemory fbMem;
	VnzRenderArg *callArg = (VnzRenderArg *)argument;
	unsigned int button;
	unsigned int bgColor;
	void *fbMemPtr;

	(void)index;
	(void)threads;
	(void)flag;

	if (callArg == NULL)
	{
		return;
	}

	if (callArg->fbidx < 0 || callArg->fbidx >= FB_COUNT)
	{
		return;
	}

	if (callArg->fbmem[callArg->fbidx] == NULL)
	{
		return;
	}

	vnzMemoryCreate(&fbMem, (uint32_t)callArg->fbmem[callArg->fbidx], FB_WIDTH * FB_HEIGHT * 4);
	if (vnzMemoryOpenPrivate(&fbMem) == 0)
	{
		return;
	}
	fbMemPtr = (void *)fbMem.vaddrVnz;

	memzero32(fbMemPtr, (FB_WIDTH * FB_HEIGHT * 4) / 32);

	button = callArg->ctrl[0].buttons;
	bgColor = RGBA8(0, 0, 0, 255);

	if ((button & CTRL_RIGHT) == CTRL_RIGHT)
	{
		callArg->fontX += 1;
	}
	if ((button & CTRL_LEFT) == CTRL_LEFT)
	{
		callArg->fontX -= 1;
	}
	if ((button & CTRL_UP) == CTRL_UP)
	{
		callArg->fontY -= 1;
	}
	if ((button & CTRL_DOWN) == CTRL_DOWN)
	{
		callArg->fontY += 1;
	}

	if (callArg->fontX < 0)
	{
		callArg->fontX = 0;
	}
	if (callArg->fontX > FB_WIDTH - 8)
	{
		callArg->fontX = FB_WIDTH - 8;
	}
	if (callArg->fontY < 0)
	{
		callArg->fontY = 0;
	}
	if (callArg->fontY > FB_HEIGHT - 16)
	{
		callArg->fontY = FB_HEIGHT - 16;
	}

	if ((button & CTRL_CROSS) == CTRL_CROSS)
	{
		bgColor = RGBA8(255, 0, 0, 255);
	}

	drawFont(
		fbMemPtr,
		callArg->fontX,
		callArg->fontY,
		"Use DPAD to move me. Hold X to make my background red.",
		RGBA8(255, 255, 255, 255),
		bgColor);

	vnzMemoryClosePrivate(&fbMem);

	//callArg->fbidx ^= 1;
}

static uint32_t currentStackPointer(void)
{
	uint32_t sp;
	__asm__ volatile("mov %0, $sp" : "=r"(sp));
	return sp;
}

int rpcVeneziaPrintfTest()
{
	VnzKernelThreadInformation information;
	uint32_t sp, used, top;

	// stdout, stdin and stdin are routed to UART0
	// Default baud rate is 115200, change here if needed
	//uart_console_set_baudrate(9600);

	vnzThreadInformation(vnzThreadCurrent(), &information);
	sp = currentStackPointer();
	top = (uint32_t)information.stack + information.stackSize;
	used = (sp < top) ? top - sp : 0;

	printf("[rpcVeneziaPrintfTest] Hello world from Venezia!\n");
	printf("[rpcVeneziaPrintfTest] stack: size=%u used=%u sp=0x%08X base=0x%08X top=0x%08X\n", information.stackSize, used, sp, (uint32_t)information.stack, top);

	return 0;
}

int rpcVeneziaHeapTest(VnzKernelVThreadResource *resource, unsigned int a1, unsigned int a2)
{
	// pdclib malloc allocates from custom Venezia heap.
	// We create it here, with user supplied args

	void *base = (void*)a1;
	unsigned int size = a2;

	printf("[rpcVeneziaHeapInit] Try init heap with: 0x%08X base, %u size\n", base, size);

	std_heap_create(base, size);

	void *mem = malloc(size - 256);
	
	printf("[rpcVeneziaHeapInit] malloc() result: 0x%08X\n", mem);

	free(mem);

	std_heap_delete();

	return 0;
}

int rpcVeneziaRender(VnzKernelVThreadResource *resource)
{
	// Grab the user argument
	// 1. Get it from the SPRAM
	volatile unsigned int *desc = (volatile unsigned int *)EXEC_DESCRIPTOR;
	unsigned int paddr = desc[0];
	unsigned int bytes = desc[1];

	VnzMemory uargMemory;
	VnzKernelVThreadContext *context;
	int32_t result = 0;

	if (resource == NULL)
	{
		printf("[rpcVeneziaRender] No VThread resource\n");
		return -1;
	}

	if (paddr == 0 || bytes < sizeof(VnzRenderArg))
	{
		printf("[rpcVeneziaRender] Invalid user argument descriptor\n");
		return -1;
	}

	// 2. Pass it through the memory access protocol to ensure the cache coherency
	vnzMemoryCreate(&uargMemory, paddr, bytes);
	if (vnzMemoryOpenPublic(&uargMemory) == 0)
	{
		printf("[rpcVeneziaRender] Failed to open user argument memory as public\n");
		return -1;
	}

	context = vnzKernelVThreadContextCreate(1, resource);
	if (context == NULL)
	{
		printf("[rpcVeneziaRender] Failed to create VThread job context\n");
		vnzMemoryClosePublic(&uargMemory);
		return -1;
	}

	if (vnzVThreadExecute(context, 0, renderJob, uargMemory.vaddrVnz, 0, 0, 0) != 0)
	{
		result = -1;
	}

	vnzKernelVThreadContextDelete(context);

	if (vnzMemoryClosePublic(&uargMemory) == 0 && result >= 0)
	{
		result = -1;
	}

	return result;
}
