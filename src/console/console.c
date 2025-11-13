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

#include <console/cbmem_console.h>
#include <console/ne2k.h>
#include <console/qemu_debugcon.h>
#include <console/spkmodem.h>
#include <console/streams.h>
#include <console/console.h>
#include <console/uart.h>
#include <console/usb.h>
#include <rules.h>

static void delay_2_seconds(void)
{
    volatile int i;
    /* Approximate 5 second delay (adjust multiplier based on CPU speed) */
    for (i = 0; i < 0x50; i++);  /* ~5 seconds on typical Geode LX */
}

void console_hw_init(void)
{
	post_code(0x1B);
	delay_2_seconds();

	__cbmemc_init();
	post_code(0x1C);
	delay_2_seconds();

	__spkmodem_init();
	post_code(0x1D);
	delay_2_seconds();

	__qemu_debugcon_init();
	post_code(0x1E);
	delay_2_seconds();

	__uart_init();
	post_code(0x2D);
	delay_2_seconds();

	__ne2k_init();
	post_code(0x2E);
	delay_2_seconds();

	__usbdebug_init();
	post_code(0x2F);
	delay_2_seconds();

}

void console_tx_byte(unsigned char byte)
{
	__cbmemc_tx_byte(byte);
	__spkmodem_tx_byte(byte);
	__qemu_debugcon_tx_byte(byte);

	/* Some consoles want newline conversion
	 * to keep terminals happy.
	 */
	if (byte == '\n') {
		__uart_tx_byte('\r');
		__usb_tx_byte('\r');
	}

	__uart_tx_byte(byte);
	__ne2k_tx_byte(byte);
	__usb_tx_byte(byte);
}

void console_tx_flush(void)
{
	__uart_tx_flush();
	__ne2k_tx_flush();
	__usb_tx_flush();
}


#if CONFIG_GDB_STUB && (ENV_ROMSTAGE || ENV_RAMSTAGE)
void gdb_hw_init(void)
{
	__gdb_hw_init();
}

void gdb_tx_byte(unsigned char byte)
{
	__gdb_tx_byte(byte);
}

void gdb_tx_flush(void)
{
	__gdb_tx_flush();
}

unsigned char gdb_rx_byte(void)
{
	return __gdb_rx_byte();
}
#endif
