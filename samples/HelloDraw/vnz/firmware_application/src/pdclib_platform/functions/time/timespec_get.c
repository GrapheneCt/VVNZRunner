#include <time.h>

/* No real-time clock. */
int timespec_get( struct timespec * ts, int base )
{
    (void) ts;
    (void) base;
    return 0;
}