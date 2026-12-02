#include <stdio.h>

#include "pdclib/_PDCLIB_glue.h"

#include <uart.h>

/* UART0 console: block until the first character arrives, then take whatever
   else is already waiting.  CR / CR LF from a terminal are normalised to the
   single '\n' that a text stream expects. */
static int swallow_lf = 0;

int _PDCLIB_fillbuffer( struct _PDCLIB_file_t * stream )
{
    _PDCLIB_size_t n = 0;
    int c;

    uart_console_init();

    do
    {
        c = uart_read( UART_RX_BUS );
    } while ( c < 0 );

    while ( ( c >= 0 ) && ( n < stream->bufsize ) )
    {
        if ( c == '\r' )
        {
            swallow_lf = 1;
            c = '\n';
        }
        else if ( ( c == '\n' ) && swallow_lf )
        {
            /* Second half of the CR LF pair: drop it. */
            swallow_lf = 0;
            c = ( n < stream->bufsize ) ? uart_read( UART_RX_BUS ) : -1;
            continue;
        }
        else
        {
            swallow_lf = 0;
        }

        stream->buffer[ n++ ] = ( char ) c;
        c = ( n < stream->bufsize ) ? uart_read( UART_RX_BUS ) : -1;
    }

    if ( n == 0 )
    {
        stream->status |= _PDCLIB_EOFFLAG;
        return EOF;
    }

    stream->pos.offset += n;
    stream->bufend = n;
    stream->bufidx = 0;
    return 0;
}
