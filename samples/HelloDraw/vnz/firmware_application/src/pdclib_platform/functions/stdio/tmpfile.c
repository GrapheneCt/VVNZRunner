#include <stdio.h>

/* No file system. */
struct _PDCLIB_file_t * tmpfile( void )
{
    return _PDCLIB_NULL;
}