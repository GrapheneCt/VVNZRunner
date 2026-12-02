/* Platform errno for the HelloDraw firmware port.

   There is no host <errno.h>: PDCLib's own <errno.h> carries the standard
   values, and the platform glue never translates a host errno.
*/
#ifndef _PDCLIB_PLATFORM_ERRNO
#define _PDCLIB_PLATFORM_ERRNO _PDCLIB_PLATFORM_ERRNO
#endif