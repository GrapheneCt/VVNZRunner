#include "pdclib/_PDCLIB_glue.h"

/* No file system. */
int _PDCLIB_remove( const char * pathname )
{
    (void) pathname;
    return -1;
}