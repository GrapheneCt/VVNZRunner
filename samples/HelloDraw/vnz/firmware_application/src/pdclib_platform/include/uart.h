#ifndef _PDCLIB_UART_H
#define _PDCLIB_UART_H _PDCLIB_UART_H

/* UART0 is the debug console (shared by ARM, cMep and Syscon on the Vita). */
#define UART_TX_BUS 0
#define UART_RX_BUS UART_TX_BUS

#define UART_DEFAULT_BAUD	115200
#define UART_CLK_3MHZ		3000000u
#define UART_CLK_12MHZ		12000000u

#define UART_REG_BASE_ADDR		0xE2030000
#define UARTCLKGEN_REG_BASE_ADDR	0xE3105000

#define UART_REGS(i)			((void *)(UART_REG_BASE_ADDR + (i) * 0x10000))
#define UARTCLKGEN_REGS(i)		((void *)(UARTCLKGEN_REG_BASE_ADDR + (i) * 4))

/* Register word indices for the pointer returned by UART_REGS() (offset / 4).
   See the Henkaku wiki "UART Registers" page. */
#define UART_REG_ENABLE			0x01	/* 0x04: port enable */
#define UART_REG_LINE_CONTROL		0x04	/* 0x10 */
#define UART_REG_MODE			0x08	/* 0x20 */
#define UART_REG_STATUS			0x0A	/* 0x28: bit 8 write FIFO not full, bit 9 ready */
#define UART_REG_RX_ACK			0x15	/* 0x54: 0x77F written after draining the read FIFO */
#define UART_REG_BAUD			0x18	/* 0x60 */
#define UART_REG_CLOCK			0x19	/* 0x64 */
#define UART_REG_RX_COUNT		0x1A	/* 0x68: bits 0-5 words available to read */
#define UART_REG_WRITE_FIFO		0x1C	/* 0x70 */
#define UART_REG_READ_FIFO		0x1E	/* 0x78 */

void uart_init(int bus);
void uart_console_init(void);		/* one-time init of the console port */
void uart_write(int bus, unsigned int data);
void uart_print(int bus, char* str);
void uart_printn(int bus, char* str, int n);

/* Receive: number of words in the read FIFO (0 if none). */
int uart_rx_available(int bus);
/* Receive: next character, or -1 if the read FIFO is empty. */
int uart_read(int bus);

/* Change the baud rate of a UART port at runtime by reprogramming its clock
   generator (3 MHz or 12 MHz input clock, integer 16-bit prescaler; the
   closest achievable rate is programmed, ties prefer the 3 MHz clock).
   Returns the baud rate actually generated, or 0 if the request cannot be
   represented (e.g. too low).  The port stays enabled; make sure it is idle
   (no character in flight) before calling. */
unsigned int uart_set_baudrate(int bus, unsigned int baud);

/* Change the baud rate of the stdio console (UART0) at runtime.  Initialises
   the console first if needed and flushes stdout/stderr at the old rate before
   reprogramming.  Returns the baud rate actually generated, or 0 on failure. */
unsigned int uart_console_set_baudrate(unsigned int baud);

#endif
