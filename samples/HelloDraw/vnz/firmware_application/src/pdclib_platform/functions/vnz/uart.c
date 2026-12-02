#include <stdio.h>

#include <uart.h>

void uart_init(int bus) {
    volatile unsigned int* uart_regs = UART_REGS(bus);
    volatile unsigned int* uartclkgen_regs = UARTCLKGEN_REGS(bus);

    uart_regs[1] = 0; // disable device

    *uartclkgen_regs = 0x1001A; // Baudrate = 115200

    uart_regs[8] = 3;
    uart_regs[4] = 1;
    uart_regs[0xC] = 0;
    uart_regs[0x18] = 0x303;
    uart_regs[0x10] = 0;
    uart_regs[0x14] = 0;
    uart_regs[0x19] = 0x10001;

    uart_regs[1] = 1; // enable device

    while (!(uart_regs[0xA] & 0x200)) {}
}

static int uart_console_ready = 0;

/* Initialise the console port once; safe to call from the PDCLib glue. */
void uart_console_init(void) {
    if (!uart_console_ready) {
        uart_init(UART_TX_BUS);
        uart_console_ready = 1;
    }
}

void uart_write(int bus, unsigned int data) {
    volatile unsigned int* uart_regs = UART_REGS(bus);

    while (!(uart_regs[0xA] & 0x100)) {}

    uart_regs[0x1C] = data;
}

void uart_print(int bus, char* str) {
    while (*str) {
        if (*str == '\n')
            uart_write(bus, '\r');

        uart_write(bus, *str++);
    }
}

void uart_printn(int bus, char* str, int n) {
    char* z = str;
    
    while (n && *z) {
        if (*z == '\n')
            uart_write(bus, '\r');

        uart_write(bus, *z++);
        
        n--;
    }
}

/* Number of words currently waiting in the read FIFO (bits 0-5 of 0x68). */
int uart_rx_available(int bus) {
    volatile unsigned int* uart_regs = UART_REGS(bus);

    return (int)(uart_regs[0x1A] & 0x3F);
}

/* Read one word from the read FIFO, or -1 when the FIFO is empty.
   When the FIFO has been drained, acknowledge it by writing 0x77F to 0x54
   (as documented for the Vita UART block). */
int uart_read(int bus) {
    volatile unsigned int* uart_regs = UART_REGS(bus);
    unsigned int data;

    if ((uart_regs[0x1A] & 0x3F) == 0)
        return -1;

    data = uart_regs[0x1E];

    if ((uart_regs[0x1A] & 0x3F) == 0)
        uart_regs[0x15] = 0x77F;

    return (int)(data & 0xFF);
}

/* Compute the clock-generator prescaler for an input clock and baud rate.
   Returns 0 when the rate cannot be generated from that clock. */
static unsigned int uart_baud_prescaler(unsigned int clock, unsigned int baud) {
    unsigned int prescaler;

    if (baud == 0)
        return 0;

    prescaler = (clock + (baud / 2)) / baud;

    if ((prescaler == 0) || (prescaler > 0xFFFF))
        return 0;

    return prescaler;
}

/* Reprogram the clock generator: bits 17:16 select the 3 MHz (1) or 12 MHz (2)
   input clock, bits 15:0 are the integer prescaler; baud = clock / prescaler.
   Both clocks are evaluated and the more accurate one wins; a tie keeps the
   3 MHz clock.  uart_init() sets the 115200 default through the same format. */
unsigned int uart_set_baudrate(int bus, unsigned int baud) {
    volatile unsigned int* uartclkgen_regs = UARTCLKGEN_REGS(bus);
    unsigned int clocks[2] = { UART_CLK_3MHZ, UART_CLK_12MHZ };
    unsigned int selectors[2] = { 1u, 2u };
    unsigned int best_actual = 0;
    unsigned int best_error = 0xFFFFFFFFu;
    unsigned int best_selector = 0;
    unsigned int best_prescaler = 0;
    int i;

    if (baud == 0)
        return 0;

    for (i = 0; i < 2; ++i) {
        unsigned int prescaler = uart_baud_prescaler(clocks[i], baud);
        unsigned int actual;
        unsigned int error;

        if (prescaler == 0)
            continue;

        actual = clocks[i] / prescaler;
        error = (actual > baud) ? (actual - baud) : (baud - actual);

        if (error < best_error) {
            best_error = error;
            best_actual = actual;
            best_selector = selectors[i];
            best_prescaler = prescaler;
        }
    }

    if (best_actual == 0)
        return 0;

    *uartclkgen_regs = (best_selector << 16) | best_prescaler;
    return best_actual;
}

/* Console convenience: make sure UART0 is initialised (at 115200 by default),
   flush pending stdio output at the old rate, then reprogram. */
unsigned int uart_console_set_baudrate(unsigned int baud) {
    uart_console_init();
    fflush(stdout);
    fflush(stderr);
    return uart_set_baudrate(UART_TX_BUS, baud);
}
