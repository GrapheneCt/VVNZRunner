#ifndef SAMPLE_MAIN_H
#define SAMPLE_MAIN_H

#include "application.h"

int rpcVeneziaPrintfTest();
int rpcVeneziaHeapTest(VnzKernelVThreadResource *resource, unsigned int a1, unsigned int a2);

int rpcVeneziaRender(VnzKernelVThreadResource *resource);

#endif