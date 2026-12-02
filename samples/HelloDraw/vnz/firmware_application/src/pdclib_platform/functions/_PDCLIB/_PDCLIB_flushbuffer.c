#include <stdio.h>

#include "pdclib/_PDCLIB_glue.h"

#include <uart.h>

/* UART0 console: send the stream buffer to the UART. */
int _PDCLIB_flushbuffer( struct _PDCLIB_file_t * stream )
{
    _PDCLIB_size_t i;

    uart_console_init();

    for ( i = 0; i < stream->bufidx; ++i )
    {
        unsigned char c = ( unsigned char ) stream->buffer[ i ];
        uart_write( UART_TX_BUS, c );
    }

    stream->pos.offset += stream->bufidx;
    stream->bufidx = 0;
    return 0;
}
