#include "pdclib/_PDCLIB_glue.h"

_PDCLIB_int_least64_t _PDCLIB_seek( struct _PDCLIB_file_t * stream,
                                    _PDCLIB_int_least64_t offset, int whence )
{
    (void) stream;
    (void) offset;
    (void) whence;
    return ( _PDCLIB_int_least64_t ) -1;
}