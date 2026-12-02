#include <time.h>

/* No real-time clock. */
time_t time( time_t * timer )
{
    if ( timer != 0 ) *timer = ( time_t ) 0;
    return ( time_t ) -1;
}