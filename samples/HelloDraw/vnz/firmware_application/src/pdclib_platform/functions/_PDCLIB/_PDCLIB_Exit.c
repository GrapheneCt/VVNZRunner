#include "pdclib/_PDCLIB_glue.h"

/* No host process to exit to.  The firmware halts here. */
void _PDCLIB_Exit( int status )
{
    (void) status;
    for ( ;; )
    {
    }
}