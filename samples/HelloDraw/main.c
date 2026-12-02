#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <kernel.h>
#include <codecengine.h>
#include <ctrl.h>
#include <display.h>

#include "../../VVNZRunner/include/vvnzrunner.h"
#include "util.h"
#include "shared.h"

#define ALIGN(x, a)	(((x) + ((a) - 1)) & ~((a) - 1))

#define IS_SIZE_ALIGNED( sizeToTest, PowerOfTwo )  \
		(((sizeToTest) & ((PowerOfTwo) - 1)) == 0)

#define VNZ_RPC_PRINTF_TEST			1
#define VNZ_RPC_HEAP_TEST			2
#define VNZ_RPC_RENDER				3

#define VNZ_FW_PATH				"app0:vnzimg.bin"

#define VNZ_HEAP_TEST_SIZE			1 * 1024 * 1024

static void *s_fbMemory[FB_COUNT];

int init()
{
	int err = SCE_OK;

	//vnzBridgeSetVeneziaExecClockFrequency(222);

	err = vnzBridgeInit(VNZ_FW_PATH);
	if (err != SCE_OK)
	{
		printf("[HelloDraw] vnzBridgeInit: 0x%X\n", err);
		return err;
	}

	return err;
}

int term()
{
	int err = 0;

	err = vnzBridgeTerm();
	if (err != SCE_OK)
	{
		printf("[HelloDraw] vnzBridgeTerm: 0x%X\n", err);
		return err;
	}

	return err;
}

void render(void *fb1, void *fb2)
{
	VnzRenderArg arg;
	VnzBridgeExecParam vparam;
	SceDisplayFrameBuf fb;
	int err = 0;

	// Setup the framebuf struct
	memset(&fb, 0, sizeof(SceDisplayFrameBuf));
	fb.size = sizeof(SceDisplayFrameBuf);
	fb.pixelformat = SCE_DISPLAY_PIXEL_A8B8G8R8;
	fb.width = FB_WIDTH;
	fb.pitch = FB_WIDTH;
	fb.height = FB_HEIGHT;

	// Setup the user argument for Venezia
	memset(&arg, 0, sizeof(VnzRenderArg));
	arg.fbmem[0] = fb1;
	arg.fbmem[1] = fb2;
	arg.fontX = 16;
	arg.fontY = 16;

	// Setup the Venezia execution parameters
	memset(&vparam, 0, sizeof(VnzBridgeExecParam));
	vparam.rpc = VNZ_RPC_RENDER;
	vparam.mode = VNZ_BRIDGE_EXEC_UARGS_MODE_SPRAM;
	vparam.uarg = &arg;
	vparam.uargsz = sizeof(VnzRenderArg);

	// Render first frame before the loop
	err = vnzBridgeExec(&vparam);
	if (err != SCE_OK)
	{
		printf("[HelloDraw] vnzBridgeExec(render): 0x%X\n", err);
		return;
	}

	// Main loop
	while (1)
	{
		sceCtrlPeekBufferPositive(0, (SceCtrlData *)&arg.ctrl[0], 1);

		err = vnzBridgeExec(&vparam);
		if (err != SCE_OK)
		{
			printf("[HelloDraw] vnzBridgeExec(render): 0x%X\n", err);
			break;
		}

		fb.base = s_fbMemory[arg.fbidx];
		sceDisplaySetFrameBuf(&fb, SCE_DISPLAY_UPDATETIMING_NEXTVSYNC);

		sceDisplayWaitVblankStart();
	}
}

int main()
{
	int err = 0;
	int i;
	int mapped[FB_COUNT] = { 0, 0 };
	int allMapped = 1;
	void *vnzMem[FB_COUNT] = { NULL, NULL };
	VnzBridgeExecParam vparam;

	SceUID mb = -1;
	SceUID umb = -1;
	void *mbBase = NULL;
	void *vaddr = NULL;
	void *paddr = NULL;
	int registered = 0;

	// Inject our Venezia firmware
	err = init();
	if (err != SCE_OK)
	{
		return 0;
	}

	memset(&vparam, 0, sizeof(VnzBridgeExecParam));

	// Printf test
	vparam.rpc = VNZ_RPC_PRINTF_TEST;
	vparam.mode = VNZ_BRIDGE_EXEC_UARGS_MODE_NONE;
	err = vnzBridgeExec(&vparam);
	if (err != SCE_OK)
	{
		printf("[HelloDraw] vnzBridgeExec(printf): 0x%X\n", err);
	}

	// Heap test: allocate main memory that only the Venezia side will use.
	mb = sceKernelAllocMemBlock("HelloDraw", SCE_KERNEL_MEMBLOCK_TYPE_USER_MAIN_PHYCONT_NC_RW,
		VNZ_HEAP_TEST_SIZE + SCE_KERNEL_1MiB, NULL);
	if (mb < 0)
	{
		printf("[HelloDraw] sceKernelAllocMemBlock: 0x%X\n", mb);
		goto heapCleanup;
	}

	err = sceKernelGetMemBlockBase(mb, &mbBase);
	if (err != SCE_OK)
	{
		printf("[HelloDraw] sceKernelGetMemBlockBase: 0x%X\n", err);
		goto heapCleanup;
	}

	umb = sceCodecEngineOpenUnmapMemBlock(mbBase, VNZ_HEAP_TEST_SIZE + SCE_KERNEL_1MiB);
	if (umb < 0)
	{
		printf("[HelloDraw] sceCodecEngineOpenUnmapMemBlock: 0x%X\n", umb);
		goto heapCleanup;
	}

	vaddr = sceCodecEngineAllocMemoryFromUnmapMemBlock(umb, VNZ_HEAP_TEST_SIZE, 256);
	if (vaddr == NULL)
	{
		printf("[HelloDraw] sceCodecEngineAllocMemoryFromUnmapMemBlock failed\n");
		goto heapCleanup;
	}

	err = sceCodecEngineRegisterUnmapMemory(vaddr, VNZ_HEAP_TEST_SIZE);
	if (err != SCE_OK)
	{
		printf("[HelloDraw] sceCodecEngineRegisterUnmapMemory: 0x%X\n", err);
		goto heapCleanup;
	}
	registered = 1;

	err = sceCodecEngineUnmapUserVAtoPA(vaddr, &paddr);
	if (err != SCE_OK)
	{
		printf("[HelloDraw] sceCodecEngineUnmapUserVAtoPA: 0x%X\n", err);
		goto heapCleanup;
	}

	vparam.rpc = VNZ_RPC_HEAP_TEST;
	vparam.arg1 = (unsigned int)(uintptr_t)paddr;
	vparam.arg2 = VNZ_HEAP_TEST_SIZE;
	err = vnzBridgeExec(&vparam);
	if (err != SCE_OK)
	{
		printf("[HelloDraw] vnzBridgeExec(heap): 0x%X\n", err);
	}

heapCleanup:
	if (registered)
	{
		sceCodecEngineUnregisterUnmapMemory(vaddr, VNZ_HEAP_TEST_SIZE);
	}
	if (umb >= 0 && vaddr != NULL)
	{
		sceCodecEngineFreeMemoryFromUnmapMemBlock(umb, vaddr);
	}
	if (umb >= 0)
	{
		sceCodecEngineCloseUnmapMemBlock(umb);
	}
	if (mb >= 0)
	{
		sceKernelFreeMemBlock(mb);
	}

	// Allocate framebuffer memory and map it to Venezia
	for (i = 0; i < FB_COUNT; i++)
	{
		s_fbMemory[i] = allocCdramMemblock(FB_WIDTH * FB_HEIGHT * 4);
		if (s_fbMemory[i] == NULL)
		{
			printf("[HelloDraw] allocCdramMemblock(%d) failed\n", i);
			allMapped = 0;
			continue;
		}

		err = vnzBridgeMapMemory(s_fbMemory[i], FB_WIDTH * FB_HEIGHT * 4, &vnzMem[i], 1);
		if (err != SCE_OK)
		{
			printf("[HelloDraw] vnzBridgeMapMemory(%d): 0x%X\n", i, err);
			allMapped = 0;
			continue;
		}

		mapped[i] = 1;
	}

	// Render frames only if both framebuffers are usable
	if (allMapped)
	{
		render(vnzMem[0], vnzMem[1]);
	}
	else
	{
		printf("[HelloDraw] framebuffer mapping failed, not rendering\n");
	}

	// Unmap and deallocate framebuffer memory
	for (i = 0; i < FB_COUNT; i++)
	{
		if (mapped[i])
		{
			err = vnzBridgeUnmapMemory(s_fbMemory[i], FB_WIDTH * FB_HEIGHT * 4, 1);
			if (err != SCE_OK)
			{
				printf("[HelloDraw] vnzBridgeUnmapMemory(%d): 0x%X\n", i, err);
			}
		}
		if (s_fbMemory[i] != NULL)
		{
			freeCdramMemblock(s_fbMemory[i]);
		}
	}

	// Restore pristine Venezia firmware
	term();

	return 0;
}
