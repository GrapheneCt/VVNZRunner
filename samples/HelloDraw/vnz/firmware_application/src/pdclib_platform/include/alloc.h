/*
 * PDCLib's <stdlib.h> has no prototype for aligned_alloc(): the C11 function
 * is not declared by the upstream header, and a caller that uses it without a
 * prototype gets an implicit int return (and truncated pointers).  Include
 * this header in code that uses aligned_alloc().
 *
 * The implementation is the platform port's functions/stdlib/alloc.c; it uses
 * the heap selected with std_heap_create() (see <heap.h>).
 */

#ifndef _PDCLIB_EXT_ALLOC_H
#define _PDCLIB_EXT_ALLOC_H

#include <stddef.h>

void * aligned_alloc( size_t alignment, size_t size );

#endif
