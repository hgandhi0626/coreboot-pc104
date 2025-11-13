/*
 * This file is part of the coreboot project.
 *
 * Copyright (C) 2003 Eric Biederman
 * Copyright (C) 2006-2010 coresystems GmbH
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; version 2 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc.
 */

#include <rules.h>
#include <stdlib.h>
#include <arch/io.h>
#include <console/uart.h>
#include <console/console.h>
#include <trace.h>
#include "uart8250reg.h"

#ifndef __ROMCC__
#include <boot/coreboot_tables.h>
#endif

/* Should support 8250, 16450, 16550, 16550A type UARTs */

/* Nominal values only, good for the range of choices Kconfig offers for
 * set of standard baudrates.
 */
#define BAUDRATE_REFCLK		(115200)
#define BAUDRATE_OVERSAMPLE	(1)

/* Expected character delay at 1200bps is 9ms for a working UART
 * and no flow-control. Assume UART as stuck if shift register
 * or FIFO takes more than 50ms per character to appear empty.
 *
 * Estimated that inb() from UART takes 1 microsecond.
 */
#define SINGLE_CHAR_TIMEOUT	(50 * 1000)
#define FIFO_TIMEOUT		(16 * SINGLE_CHAR_TIMEOUT)

static void delay_2_seconds(void)
{
    volatile int i;
    /* Approximate 5 second delay (adjust multiplier based on CPU speed) */
    for (i = 0; i < 0x50; i++);  /* ~5 seconds on typical Geode LX */
}

static int uart8250_can_tx_byte(unsigned base_port)
{
	// return inb(base_port + UART8250_LSR) & UART8250_LSR_THRE;
	return 1;
}

static void uart8250_tx_byte(unsigned base_port, unsigned char data)
{
	unsigned long int i = SINGLE_CHAR_TIMEOUT;
	while (i-- && !uart8250_can_tx_byte(base_port));
	outb(data, base_port + UART8250_TBR);
}

static void uart8250_tx_flush(unsigned base_port)
{
	// unsigned long int i = FIFO_TIMEOUT;
	// while (i-- && !(inb(base_port + UART8250_LSR) & UART8250_LSR_TEMT));
	volatile int i;
    for (i = 0; i < 10000; i++);  /* Longer delay for flush */
}

static int uart8250_can_rx_byte(unsigned base_port)
{
	// return inb(base_port + UART8250_LSR) & UART8250_LSR_DR;
	return 1;
}

static unsigned char uart8250_rx_byte(unsigned base_port)
{
	unsigned long int i = SINGLE_CHAR_TIMEOUT;
	while (i-- && !uart8250_can_rx_byte(base_port));

	if (i)
		return inb(base_port + UART8250_RBR);
	else
		return 0x0;
}

// static void uart_diagnostic_test(unsigned base_port)
// {
//     post_code(0x90);
//     delay_2_seconds();
    
//     /* Read all UART registers */
//     uint8_t lsr = inb(base_port + UART8250_LSR);    /* Line Status Register */
//     // uint8_t lcr = inb(base_port + UART8250_LCR);    /* Line Control Register */  
//     // uint8_t mcr = inb(base_port + UART8250_MCR);    /* Modem Control Register */
//     // uint8_t iir = inb(base_port + UART8250_IIR);    /* Interrupt ID Register */
    
//     post_code(0x91);
//     delay_2_seconds();
    
//     /* Check if UART responds at all */
//     outb(0x55, base_port + UART8250_SCR);           /* Write test pattern to scratch register */
//     uint8_t scr = inb(base_port + UART8250_SCR);    /* Read it back */
    
//     post_code(0x92);
//     delay_2_seconds();
    
//     if (scr != 0x55) {
//         post_code(0xF0);         /* UART not responding */
//         delay_2_seconds();
//         // while(1);
//     }
    
//     /* Post the actual LSR value for debugging */
//     post_code(lsr);              /* Show actual LSR value */
//     delay_2_seconds();
    
//     /* Check LSR.THRE specifically */
//     if (!(lsr & UART8250_LSR_THRE)) {
//         post_code(0xF1);         /* THRE not empty - UART stuck */
//         delay_2_seconds();
//         // while(1);
//     }
    
//     /* Check if transmitter is completely empty */
//     if (!(lsr & UART8250_LSR_TEMT)) {
//         post_code(0xF2);         /* Transmitter not empty */
//         delay_2_seconds();
//         // while(1);
//     }
    
//     post_code(0x93);             /* All UART tests passed */
//     delay_2_seconds();
// }

static void uart8250_init(unsigned base_port, unsigned divisor)
{
	post_code(0x22);
	delay_2_seconds();

	DISABLE_TRACE;
	/* Disable interrupts */
	post_code(0x23);
	delay_2_seconds();

	outb(0x0, base_port + UART8250_IER);
	post_code(0x24);
	delay_2_seconds();

	/* Enable FIFOs */
	outb(UART8250_FCR_FIFO_EN, base_port + UART8250_FCR);
	post_code(0x25);
	delay_2_seconds();

	/* assert DTR and RTS so the other end is happy */
	outb(UART8250_MCR_DTR | UART8250_MCR_RTS, base_port + UART8250_MCR);
	post_code(0x26);
	delay_2_seconds();

	/* DLAB on */
	outb(UART8250_LCR_DLAB | CONFIG_TTYS0_LCS, base_port + UART8250_LCR);
	post_code(0x27);
	delay_2_seconds();

	/* Set Baud Rate Divisor. 12 ==> 9600 Baud */
	outb(divisor & 0xFF,   base_port + UART8250_DLL);
	post_code(0x28);
	delay_2_seconds();

	outb((divisor >> 8) & 0xFF,    base_port + UART8250_DLM);
	post_code(0x29);
	delay_2_seconds();

	/* Set to 3 for 8N1 */
	outb(CONFIG_TTYS0_LCS, base_port + UART8250_LCR);
	post_code(0x2A);
	delay_2_seconds();
	ENABLE_TRACE;

	post_code(0x2B);
	delay_2_seconds();

	//uart_diagnostic_test(base_port);
}

static const unsigned bases[] = { 0x3f8, 0x2f8, 0x3e8, 0x2e8 };

uintptr_t uart_platform_base(int idx)
{
	if (idx < ARRAY_SIZE(bases))
		return bases[idx];
	return 0;
}

// static void debug_uart_lsr(void)
// {
//     unsigned char lsr;
//     int attempts;
    
//     for (attempts = 0; attempts < 2; attempts++) {
//         lsr = inb(0x3FD);  /* Read LSR */
        
//         post_code(0x40 + attempts);  /* Show attempt number */
//         delay_2_seconds();
        
//         post_code(0x50 + (lsr & 0x0F));     /* LSR low nibble */
//         delay_2_seconds();

//         post_code(0x60 + ((lsr >> 4) & 0x0F)); /* LSR high nibble */
//         delay_2_seconds();

//         if (lsr & 0x20) {  /* If THRE is set */
//             post_code(0x77);  /* UART ready! */
//             delay_2_seconds();
//             return;
//         }
        
//         /* Wait and try again */
//         volatile int i;
//         for (i = 0; i < 10000; i++);
//     }
    
//     post_code(0x7F);  /* UART never became ready */
//     delay_2_seconds();
// }

void uart_init(int idx)
{
	unsigned int div;
	post_code(0x1F);
	delay_2_seconds();
	div = uart_baudrate_divisor(default_baudrate(), BAUDRATE_REFCLK,
		BAUDRATE_OVERSAMPLE);
	post_code(0x21);
	delay_2_seconds();
	uart8250_init(uart_platform_base(idx), div);
	// debug_uart_lsr();
	post_code(0x2C);
	delay_2_seconds();
}

void uart_tx_byte(int idx, unsigned char data)
{
	uart8250_tx_byte(uart_platform_base(idx), data);
}

unsigned char uart_rx_byte(int idx)
{
	return uart8250_rx_byte(uart_platform_base(idx));
}

void uart_tx_flush(int idx)
{
	uart8250_tx_flush(uart_platform_base(idx));
}

#if ENV_RAMSTAGE
void uart_fill_lb(void *data)
{
	struct lb_serial serial;
	serial.type = LB_SERIAL_TYPE_IO_MAPPED;
	serial.baseaddr = uart_platform_base(CONFIG_UART_FOR_CONSOLE);
	serial.baud = default_baudrate();
	serial.regwidth = 1;
	lb_add_serial(&serial, data);

	lb_add_console(LB_TAG_CONSOLE_SERIAL8250, data);
}
#endif
