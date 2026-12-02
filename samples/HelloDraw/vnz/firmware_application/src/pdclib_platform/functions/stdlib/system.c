#include <stdlib.h>

/* No command processor. */
int system( const char * string )
{
    (void) string;
    return -1;
}