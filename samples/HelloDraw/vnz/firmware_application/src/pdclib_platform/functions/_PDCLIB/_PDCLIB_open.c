#include "pdclib/_PDCLIB_glue.h"

/* No file system. */
_PDCLIB_fd_t _PDCLIB_open( const char * const filename, unsigned int mode )
{
    (void) filename;
    (void) mode;
    return _PDCLIB_NOHANDLE;
}