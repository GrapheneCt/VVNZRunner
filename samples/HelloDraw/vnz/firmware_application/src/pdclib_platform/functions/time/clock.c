#include <time.h>

/* No clock. */
clock_t clock( void )
{
    return ( clock_t ) -1;
}