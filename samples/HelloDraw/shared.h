#pragma once

#include <stdint.h>

#define FB_WIDTH				960
#define FB_HEIGHT				544
#define FB_COUNT				2

#define CTRL_UP					(1<<4)
#define CTRL_RIGHT				(1<<5)
#define CTRL_DOWN				(1<<6)
#define CTRL_LEFT				(1<<7)
#define CTRL_CROSS				(1<<14)

typedef struct SharedCtrlData {
	uint64_t	timeStamp;						
	uint32_t	buttons;						
	uint8_t		lx;					
	uint8_t		ly;						
	uint8_t		rx;					
	uint8_t		ry;					
	uint8_t		rsrv[16];					
} SharedCtrlData;

typedef struct VnzRenderArg {
	int fbidx;
	void *fbmem[FB_COUNT];
	SharedCtrlData ctrl[2];
	int fontX;
	int fontY;
} VnzRenderArg;