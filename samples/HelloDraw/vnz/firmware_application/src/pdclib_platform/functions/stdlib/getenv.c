#include <stdlib.h>

/* No environment. */
char * getenv( const char * name )
{
    (void) name;
    return ( char * ) 0;
}