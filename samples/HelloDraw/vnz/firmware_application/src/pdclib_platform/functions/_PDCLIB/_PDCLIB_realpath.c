#include "pdclib/_PDCLIB_glue.h"

/* No file system. */
char * _PDCLIB_realpath( const char * path )
{
    (void) path;
    return _PDCLIB_NULL;
}