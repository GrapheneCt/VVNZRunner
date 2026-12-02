#include "pdclib/_PDCLIB_glue.h"

/* No file system. */
int _PDCLIB_rename( const char * oldpath, const char * newpath )
{
    (void) oldpath;
    (void) newpath;
    return -1;
}