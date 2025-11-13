/*
 * This file is part of the coreboot project.
 *
 * Copyright (C) 2003 Eric Biederman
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

#include <build.h>
#include <console/streams.h>
#include <console/early_print.h>
#include <console/loglevel.h>

static void delay_2_seconds(void)
{
    volatile int i;
    /* Approximate 5 second delay (adjust multiplier based on CPU speed) */
    for (i = 0; i < 0x50; i++);  /* ~5 seconds on typical Geode LX */
}

/* Include the sources. */
#if CONFIG_CONSOLE_SERIAL && CONFIG_DRIVERS_UART_8250IO
#include "drivers/uart/util.c"
#include "drivers/uart/uart8250io.c"
#endif
#if CONFIG_CONSOLE_NE2K
#include "drivers/net/ne2k.c"
#endif

void console_hw_init(void)
{
	post_code(0x1B);
	delay_2_seconds();
#if CONFIG_CONSOLE_SERIAL
	uart_init(CONFIG_UART_FOR_CONSOLE);
#endif
#if CONFIG_CONSOLE_NE2K
	ne2k_init(CONFIG_CONSOLE_NE2K_IO_PORT);
#endif
	post_code(0x2A);
	delay_2_seconds();
}

void console_tx_byte(unsigned char byte)
{
#if CONFIG_CONSOLE_SERIAL
	uart_tx_byte(CONFIG_UART_FOR_CONSOLE, byte);
#endif
#if CONFIG_CONSOLE_NE2K
	ne2k_append_data_byte(byte, CONFIG_CONSOLE_NE2K_IO_PORT);
#endif
}

void console_tx_flush(void)
{
#if CONFIG_CONSOLE_SERIAL
	uart_tx_flush(CONFIG_UART_FOR_CONSOLE);
#endif
#if CONFIG_CONSOLE_NE2K
	ne2k_transmit(CONFIG_CONSOLE_NE2K_IO_PORT);
#endif
}

#include <console/early_print.c>
#include <console/post.c>
#include <console/die.c>

void console_init(void)
{
	post_code(0x19);
	delay_2_seconds();
	// static const char console_test[] =
	// 	"\n\ncoreboot-"
	// 	COREBOOT_VERSION
	// 	COREBOOT_EXTRA_VERSION
	// 	" "
	// 	COREBOOT_BUILD
	// 	" romstage starting...\n";

	post_code(0x1A);
	delay_2_seconds();
	console_hw_init();
	post_code(0x2B);
	delay_2_seconds();

	print_info(console_test);
	post_code(0x2C);
	delay_2_seconds();
}

void die(const char *msg)
{
	print_emerg(msg);
	halt();
}
