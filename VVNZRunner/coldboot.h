#ifndef _VVNZRUNNER_COLDBOOT_H
#define _VVNZRUNNER_COLDBOOT_H

#include <stdint.h>
#include <scetypes.h>

// Resolve the internal wrapper functions and hook the resume path. Called from module_start(). 
int _vnzColdBootModuleStart(SceUID modid);

// 1 if the wrapper module was resolved and the resume hook installed.
int _vnzInjectionReady();

// Read the Pervasive2 mapping words the wrapper programmed. Call before the suspend.
void _vnzCacheBootRegisters();

// While Venezia is suspended: load the pristine image with the SBL firmware loader, then overlay
// the caller's image on top of it. The file can be longer than the image (a memblock dump): only
// the image part is applied. The file descriptor has to be opened by the caller.
void _vnzSetInjectedImagePath(const char *path);
int _vnzPrepareImage(SceOff fileSize);

// While Venezia is suspended: load the pristine image with the SBL firmware loader.
int _vnzPreparePristineImage();

// 1 if the image memblock was modified by the last preparation (so a normal resume can no longer work).
int _vnzImageTouched();

// The next _sceVeneziaResume() performs a cold boot of the current image memblock contents.
void _vnzArmColdBoot();

// 1 if the last armed resume performed a successful cold boot.
int _vnzColdBootSucceeded();

// Recreate the host side of the boot (VThread resource). Call after the resume events.
int _vnzFinishColdBoot();

// Select where the Venezia crash record is dumped: 0 = debug output, 1 = file.
void _vnzSetCrashDumpFile(int enabled);

// Print or write the Venezia crash record, if present.
void _vnzDumpCrashRecord(void);

#endif /* _VVNZRUNNER_COLDBOOT_H */

