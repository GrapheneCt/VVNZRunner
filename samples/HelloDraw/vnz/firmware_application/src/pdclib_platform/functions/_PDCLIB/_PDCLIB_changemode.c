#include <limits.h>

#include "pdclib/_PDCLIB_glue.h"

/* Mode changes are not supported: close the stream and fail. */
int _PDCLIB_changemode( struct _PDCLIB_file_t * stream, unsigned int mode )
{
    (void) stream;
    (void) mode;
    return INT_MIN;
}