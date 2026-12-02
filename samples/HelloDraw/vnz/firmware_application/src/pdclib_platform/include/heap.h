#ifndef _PDCLIB_HEAP_H
#define _PDCLIB_HEAP_H

#include <stdint.h>

/* Create/delete the heap that PDCLib's allocation functions use.
   base/size describe a range the application owns (Venezia physical address);
   the range must be public-window convertible and must not overlap the
   kernel's existing heaps.  Returns 0 on success, -1 on failure. */
int32_t std_heap_create(void *base, unsigned int size);
int32_t std_heap_delete(void);

#endif