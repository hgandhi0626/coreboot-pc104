/*
 * This file is part of the coreboot project.
 *
 * Copyright (C) 2007 Advanced Micro Devices, Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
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

/*
 * cs5536_early_setup.c:	Early chipset initialization for CS5536 companion device
 *	This file implements the initialization sequence documented in section 4.2 of
 *	AMD Geode GX Processor CS5536 Companion Device GeodeROM Porting Guide.
 */

//  #include <arch/io.h>
// #include <delay.h>

// // Add these definitions:
// #define PIT_CH0_DATA   0x40
// #define PIT_CMD        0x43
// #define PIT_MODE2      0x34  /* ch0, lobyte/hibyte, mode 2 (rate gen) */

// static uint16_t pit_read_back(void)
// {
//     /* Latch then read ch0 counter (lo/hi). */
//     outb(0x00, PIT_CMD); /* Counter latch for ch0 (00b) */
//     uint8_t lo = inb(PIT_CH0_DATA);
//     uint8_t hi = inb(PIT_CH0_DATA);
//     return (hi << 8) | lo;
// }

// static int pit_14mhz_selftest(void)
// {
//     /* Program ~100 Hz: 14.31818 MHz / 12 / 11932 ≈ 100 Hz */
//     const uint16_t reload = 11932;
//     outb(PIT_MODE2, PIT_CMD);
//     outb(reload & 0xFF, PIT_CH0_DATA);
//     outb(reload >> 8,    PIT_CH0_DATA);

//     /* Read a few times and ensure it decrements and wraps. */
//     uint16_t c1 = pit_read_back();
//     delay_2_seconds();  /* Use your existing delay function */
//     uint16_t c2 = pit_read_back();
//     delay_2_seconds();
//     uint16_t c3 = pit_read_back();

//     /* Expect c2 < c1, c3 < c2 (with modulo behavior). */
//     int ok = 0;
//     if ((uint16_t)(c1 - c2) > 50 && (uint16_t)(c2 - c3) > 50) ok = 1;

//     post_code(ok ? 0xA1 : 0xE1); /* A1 = 14MHz OK, E1 = fail */
//     delay_2_seconds();
//     return ok ? 0 : -1;
// }

/**
 * @brief Setup PCI IDSEL for CS5536
 */
static void cs5536_setup_extmsr(void)
{
	msr_t msr;

	/* forward MSR access to CS5536_GLINK_PORT_NUM to CS5536_DEV_NUM */
	msr.hi = msr.lo = 0x00000000;
#if CS5536_GLINK_PORT_NUM <= 4
	msr.lo = CS5536_DEV_NUM << (unsigned char)((CS5536_GLINK_PORT_NUM - 1) * 8);
#else
	msr.hi = CS5536_DEV_NUM << (unsigned char)((CS5536_GLINK_PORT_NUM - 5) * 8);
#endif
	wrmsr(GLPCI_ExtMSR, msr);
}

static void cs5536_setup_idsel(void)
{
	/* write IDSEL to the write once register at address 0x0000 */
	outl(0x1 << (CS5536_DEV_NUM + 10), 0);
}

static void cs5536_usb_swapsif(void)
{
	msr_t msr;

	msr = rdmsr(USB1_SB_GLD_MSR_CAP + 0x5);
	//USB Serial short detect bit.
	if (msr.hi & 0x10) {
		/* We need to preserve bits 32,33,35 and not clear any BIST
		 * error, but clear the SERSHRT error bit */

		msr.hi &= 0xFFFFFFFB;
		wrmsr(USB1_SB_GLD_MSR_CAP + 0x5, msr);
	}
}

static void cs5536_setup_iobase(void)
{
	msr_t msr;
	/* setup LBAR for SMBus controller */
	msr.hi = 0x0000f001;
	msr.lo = SMBUS_IO_BASE;
	wrmsr(MDD_LBAR_SMB, msr);

	/* setup LBAR for GPIO */
	msr.hi = 0x0000f001;
	msr.lo = GPIO_IO_BASE;
	wrmsr(MDD_LBAR_GPIO, msr);

	/* setup LBAR for MFGPT */
	msr.hi = 0x0000f001;
	msr.lo = MFGPT_IO_BASE;
	wrmsr(MDD_LBAR_MFGPT, msr);

	/* setup LBAR for ACPI */
	msr.hi = 0x0000f001;
	msr.lo = ACPI_IO_BASE;
	wrmsr(MDD_LBAR_ACPI, msr);

	/* setup LBAR for PM Support */
	msr.hi = 0x0000f001;
	msr.lo = PMS_IO_BASE;
	wrmsr(MDD_LBAR_PMS, msr);
}

static void cs5536_setup_power_button(void)
{
#if CONFIG_ENABLE_POWER_BUTTON
	outl(0x40020000, PMS_IO_BASE + 0x40);
#endif

	/* setup WORK_AUX/GPIO24, it is the external signal for 5536
	 * vsb_work_aux controls all voltage rails except Vstandby & Vmem.
	 * We need to enable, OUT_AUX1 and OUTPUT_ENABLE in this order.
	 * If WORK_AUX/GPIO24 is not enabled then soft-off will not work.
	 */
	outl(GPIOH_24_SET, GPIO_IO_BASE + GPIOH_OUT_AUX1_SELECT);
	outl(GPIOH_24_SET, GPIO_IO_BASE + GPIOH_OUTPUT_ENABLE);

}

static void cs5536_setup_gpio(void)
{
	uint32_t val;

	/* setup GPIO pins 14/15 for SDA/SCL */
	// double  check this
	val = GPIOL_15_SET | GPIOL_14_SET;
	/* Output Enable */
	outl(val, GPIO_IO_BASE + GPIOL_OUT_AUX1_SELECT);
	/* Output AUX1 */
	outl(val, GPIO_IO_BASE + GPIOL_OUTPUT_ENABLE);
	/* Input Enable */
	outl(val, GPIO_IO_BASE + GPIOL_IN_AUX1_SELECT);
	/* Input AUX1 */
	outl(val, GPIO_IO_BASE + GPIOL_INPUT_ENABLE);
}

void cs5536_disable_internal_uart(void)
{
	msr_t msr;
	/* The UARTs default to enabled.
	 * Disable and reset them and configure them later. (SIO init)
	 */
	msr = rdmsr(MDD_UART1_CONF);
	msr.lo = 1;		// reset
	wrmsr(MDD_UART1_CONF, msr);
	msr.lo = 0;		// disabled
	wrmsr(MDD_UART1_CONF, msr);

	msr = rdmsr(MDD_UART2_CONF);
	msr.lo = 1;		// reset
	wrmsr(MDD_UART2_CONF, msr);
	msr.lo = 0;		// disabled
	wrmsr(MDD_UART2_CONF, msr);
}

static void cs5536_setup_cis_mode(void)
{
	msr_t msr;

	/* Setup CPU serial SouthBridge interface to mode C. */
	msr = rdmsr(GLPCI_SB_CTRL);
	msr.lo &= ~0x18;
	msr.lo |= 0x10;
	wrmsr(GLPCI_SB_CTRL, msr);
}

// static void test_uart_after_enable(void)
// {
//     /* Test UART transmission after it's enabled */
//     post_code(0x80);
//     delay_2_seconds();
    
//     /* Send single character directly to UART */
//     outb('U', 0x3F8);  /* Send 'U' to UART TX register */
//     post_code(0x81);
//     delay_2_seconds();
    
//     /* Check UART Line Status Register */
//     unsigned char lsr = inb(0x3FD);  /* Read LSR */
//     post_code(0x82 + (lsr & 0x0F));  /* Show LSR low nibble (0x82-0x91) */
//     delay_2_seconds();
    
//     /* Send another character */
//     outb('T', 0x3F8);
//     post_code(0x90);
//     delay_2_seconds();
// }

// static void uart_baud_clock_test(void)
// {
//     msr_t msr;
    
//     post_code(0x70);
//     delay_2_seconds();
    
//     /* First ensure UART is enabled with normal settings */
//     msr.lo = (1 << 4) | (1 << 1);  /* EN_BANKS=1, DEVEN=1 */
//     msr.hi = 0;
//     wrmsr(MDD_UART1_CONF, msr);
    
//     post_code(0x71);
//     delay_2_seconds();
    
//     /* Enable TEST mode - this should output baud clock on TX */
//     msr.lo = (1 << 4) | (1 << 3) | (1 << 1);  /* EN_BANKS=1, TEST=1, DEVEN=1 */
//     msr.hi = 0;
//     wrmsr(MDD_UART1_CONF, msr);
    
//     post_code(0x72);  /* Baud clock should be active on GPIO8/TX now */
//     delay_2_seconds();
//     delay_2_seconds();  /* Extra time to measure with scope */
//     delay_2_seconds();
    
//     /* Test different baud rates by changing divisor */
//     /* Set baud rate to 115200 (divisor = 1) for high frequency clock */
//     outb(0x83, 0x3FB);  /* Set DLAB=1 to access divisor */
//     outb(0x01, 0x3F8);  /* Divisor low = 1 (115200 baud) */
//     outb(0x00, 0x3F9);  /* Divisor high = 0 */
//     outb(0x03, 0x3FB);  /* Clear DLAB, set 8N1 */
    
//     post_code(0x73);  /* High frequency baud clock */
//     delay_2_seconds();
//     delay_2_seconds();
//     delay_2_seconds();
    
//     /* Change to slower baud rate for easier measurement */
//     outb(0x83, 0x3FB);  /* Set DLAB=1 */
//     outb(0x60, 0x3F8);  /* Divisor low = 0x60 (1200 baud) */
//     outb(0x00, 0x3F9);  /* Divisor high = 0 */
//     outb(0x03, 0x3FB);  /* Clear DLAB */
    
//     post_code(0x74);  /* Low frequency baud clock */
//     delay_2_seconds();
//     delay_2_seconds();
//     delay_2_seconds();
    
//     /* Turn off TEST mode */
//     msr.lo = (1 << 4) | (1 << 1);  /* EN_BANKS=1, DEVEN=1, TEST=0 */
//     msr.hi = 0;
//     wrmsr(MDD_UART1_CONF, msr);
    
//     post_code(0x75);  /* TEST mode disabled */    
// }

/**
 * Enable the on-chip UART.
 *
 * See page 412 of the AMD Geode CS5536 Companion Device data book.
 */
static void cs5536_setup_onchipuart1(void)
{
	msr_t msr;

	/* Setup early for polling only mode.
	 * 1. Enable GPIO 8 to OUT_AUX1, 9 to IN_AUX1.
	 *        GPIO LBAR + 0x04, LBAR + 0x10, LBAR + 0x20, LBAR + 34
	 * 2. Enable UART I/O space in MDD.
	 *        MSR 0x51400014 bit 18:16
	 * 3. Enable UART controller.
	 *        MSR 0x5140003A bit 0, 1
	 */

	/* GPIO8 - UART1_TX */
	/* Set: Output Enable (0x4) */
	outl(GPIOL_8_SET, GPIO_IO_BASE + GPIOL_OUTPUT_ENABLE);
	/* Set: OUTAUX1 Select (0x10) */
	outl(GPIOL_8_SET, GPIO_IO_BASE + GPIOL_OUT_AUX1_SELECT);
	
	/* GPIO9 - UART1_RX */
	/* Set: Input Enable (0x20) */
	outl(GPIOL_9_SET, GPIO_IO_BASE + GPIOL_INPUT_ENABLE);
	/* Set: INAUX1 Select (0x34) */
	outl(GPIOL_9_SET, GPIO_IO_BASE + GPIOL_IN_AUX1_SELECT);

	/* Set address to 0x3F8. */
	msr = rdmsr(MDD_LEG_IO);
	msr.lo |= 0x7 << 16;
	wrmsr(MDD_LEG_IO, msr);

	// /* CHECK CLOCK STATUS BEFORE ENABLING UART */
    // msr_t clk_status = rdmsr(MSR_SB_GLCP + 0x11);  /* Read 0x51700011 */
    // post_code(0xC0 + (clk_status.lo & 0x0F));        /* Show low nibble */
    // delay_2_seconds();
    // post_code(0xC4 + ((clk_status.lo >> 4) & 0x0F)); /* Show next nibble */
    // delay_2_seconds();
    // post_code(0xC8 + ((clk_status.lo >> 8) & 0x0F)); /* Show bits 11-8 */
    // delay_2_seconds();

	post_code(0x15);
	delay_2_seconds();

	/* Bit 1 = DEVEN (device enable)
	 * Bit 4 = EN_BANKS (allow access to the upper banks)
	 */
	msr.lo = (1 << 4) | (1 << 1);
	msr.hi = 0;

	/* Enable COM1. */
	wrmsr(MDD_UART1_CONF, msr);
	post_code(0x16);
	delay_2_seconds();

	//uart_baud_clock_test();
}

static void cs5536_setup_onchipuart2(void)
{
	msr_t msr;

	/* GPIO4 - UART2_TX */
	/* Set: Output Enable  (0x4) */
	outl(GPIOL_4_SET, GPIO_IO_BASE + GPIOL_OUTPUT_ENABLE);
	/* Set: OUTAUX1 Select (0x10) */
	outl(GPIOL_4_SET, GPIO_IO_BASE + GPIOL_OUT_AUX1_SELECT);
	/* GPIO4 - UART2_RX */
	/* Set: Input Enable   (0x20) */
	outl(GPIOL_3_SET, GPIO_IO_BASE + GPIOL_INPUT_ENABLE);
	/* Set: INAUX1 Select  (0x34) */
	outl(GPIOL_3_SET, GPIO_IO_BASE + GPIOL_IN_AUX1_SELECT);

	/* Set: GPIO 3 + 3 Pull Up  (0x18) */
	outl(GPIOL_3_SET | GPIOL_4_SET,
	     GPIO_IO_BASE + GPIOL_PULLUP_ENABLE);

	/* set address to 2F8 */
	msr = rdmsr(MDD_LEG_IO);
	msr.lo |= 0x5 << 20;
	wrmsr(MDD_LEG_IO, msr);

	post_code(0x15);
	delay_2_seconds();
	/* Bit 1 = DEVEN (device enable)
	 * Bit 4 = EN_BANKS (allow access to the upper banks
	 */
	msr.lo = (1 << 4) | (1 << 1);
	msr.hi = 0;

	/* enable COM2 */
	wrmsr(MDD_UART2_CONF, msr);
	post_code(0x16);
	delay_2_seconds();
}

void cs5536_setup_onchipuart(int uart)
{
	switch (uart) {
	case 1:
		cs5536_setup_onchipuart1();
		break;
	case 2:
		cs5536_setup_onchipuart2();
		break;
	}
}


/* note: you can't do prints in here in most cases,
 * and we don't want to hang on serial, so they are
 * commented out
 */
static void cs5536_early_setup(void)
{
	msr_t msr;

	cs5536_setup_extmsr();
	post_code(0x0C);
	delay_2_seconds();

	// pit_14mhz_selftest();

	cs5536_setup_cis_mode();
	post_code(0x0D);
	delay_2_seconds();

	msr = rdmsr(GLCP_SYS_RSTPLL);
	if (msr.lo & (0x3f << 26)) {
		/* PLL is already set and we are reboot from PLL reset */
		printk(BIOS_DEBUG, "reboot from BIOS reset\n");
		return;
	}
	//printk(BIOS_DEBUG, "Setup idsel\n");
	cs5536_setup_idsel();
	post_code(0x0E);
	delay_2_seconds();

	//printk(BIOS_DEBUG, "Setup iobase\n");
	cs5536_usb_swapsif();
	post_code(0x0F);
	delay_2_seconds();

	cs5536_setup_iobase();
	post_code(0x10);
	delay_2_seconds();

	//printk(BIOS_DEBUG, "Setup gpio\n");
	cs5536_setup_gpio();
	post_code(0x11);
	delay_2_seconds();

	// /* CHECK CLOCK STATUS BEFORE ENABLING UART */
    // msr_t clk_status = rdmsr(MSR_SB_GLCP + 0x11);  /* Read 0x51700011 */
    // post_code(0xC0 + (clk_status.lo & 0x0F));        /* Show low nibble */
    // delay_2_seconds();
    // post_code(0xC4 + ((clk_status.lo >> 4) & 0x0F)); /* Show next nibble */
    // delay_2_seconds();
    // post_code(0xC8 + ((clk_status.lo >> 8) & 0x0F)); /* Show bits 11-8 */
    // delay_2_seconds();

	//printk(BIOS_DEBUG, "Setup smbus\n");
	cs5536_enable_smbus();
	post_code(0x12);
	delay_2_seconds();

	//printk(BIOS_DEBUG, "Setup power button\n");
	cs5536_setup_power_button();
	post_code(0x13);
	delay_2_seconds();
}
