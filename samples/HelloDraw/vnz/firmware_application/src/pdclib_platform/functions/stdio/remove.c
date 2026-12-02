#include <stdio.h>

/* No file system. */
int remove( const char * pathname )
{
    (void) pathname;
    return -1;
}