#include <stdlib.h>

/* No environment (Annex K). */
int getenv_s( size_t * len, char * value, size_t maxsize, const char * name )
{
    (void) name;
    if ( len != 0 ) *len = 0;
    if ( value != 0 && maxsize != 0 ) value[ 0 ] = '\0';
    return 0;
}