#include <stdio.h>
#include <kernel.h>

#include "../VVNZRunner/include/vvnzrunner.h"

int main()
{
	int ret = 0;

	printf("[VVNZRunner_test] Test begin");

	ret = vnzBridgeInit("app0:vnz_test.bin");
	if (ret != SCE_OK)
	{
		printf("[VVNZRunner_test] vnzBridgeInit() failed: 0x%08X\n", ret);
	}

	sceKernelDelayThread(1000);

	ret = vnzBridgeTerm();
	if (ret != SCE_OK)
	{
		printf("[VVNZRunner_test] vnzBridgeTerm() failed: 0x%08X\n", ret);
	}

	return 0;
}