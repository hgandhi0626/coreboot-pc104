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

#include <stdint.h>
#include <stdlib.h>
#include <spd.h>
#include <device/pci_def.h>
#include <arch/io.h>
#include <device/pnp_def.h>
#include <console/console.h>
#include <lib.h>
#include <cpu/x86/bist.h>
#include <cpu/x86/msr.h>
#include <cpu/amd/lxdef.h>
#include <cpu/amd/car.h>
#include <southbridge/amd/cs5536/cs5536.h>
#include <northbridge/amd/lx/raminit.h>

#define SERIAL_DEV PNP_DEV(0x2e, W83627HF_SP1)

/* The ALIX.2D has no SMBus; the setup is hard-wired. */
static void cs5536_enable_smbus(void) { post_code(0x6E); }

// #include "southbridge/amd/cs5536/early_smbus.c"
#include "southbridge/amd/cs5536/early_setup.c"

/* The part is a Hynix hy5du121622ctp-d43.
 *
 * HY 5D U 12 16 2 2 C <blank> T <blank> P D43
 * Hynix
 * DDR SDRAM (5D)
 * VDD 2.5 VDDQ 2.5 (U)
 * 512M 8K REFRESH (12)
 * x16 (16)
 * 4banks (2)
 * SSTL_2 (2)
 * 4th GEN die (C)
 * Normal Power Consumption (<blank> )
 * TSOP (T)
 * Single Die (<blank>)
 * Lead Free (P)
 * DDR400 3-3-3 (D43)
 */
/* SPD array */
static const u8 spdbytes[] = {
	[SPD_ACCEPTABLE_CAS_LATENCIES] = 0x10,
	[SPD_BANK_DENSITY] = 0x40,
	[SPD_DEVICE_ATTRIBUTES_GENERAL] = 0xff,
	[SPD_MEMORY_TYPE] = 7,
	[SPD_MIN_CYCLE_TIME_AT_CAS_MAX] = 10, /* A guess for the tRAC value */
	[SPD_MODULE_ATTRIBUTES] = 0xff, /* FIXME later when we figure out. */
	[SPD_NUM_BANKS_PER_SDRAM] = 4,
	[SPD_PRIMARY_SDRAM_WIDTH] = 8,
	[SPD_NUM_DIMM_BANKS] = 1, /* ALIX1.C is 1 bank. */
	[SPD_NUM_COLUMNS] = 0xa,
	[SPD_NUM_ROWS] = 3,
	[SPD_REFRESH] = 0x3a,
	[SPD_SDRAM_CYCLE_TIME_2ND] = 60,
	[SPD_SDRAM_CYCLE_TIME_3RD] = 75,
	[SPD_tRAS] = 40,
	[SPD_tRCD] = 15,
	[SPD_tRFC] = 70,
	[SPD_tRP] = 15,
	[SPD_tRRD] = 10,
};

/* SPD array - PC-104 params*/
// static const u8 spdbytes[] = {
// 	[SPD_ACCEPTABLE_CAS_LATENCIES] = 0x08,
// 	[SPD_BANK_DENSITY] = 0x40,
// 	[SPD_DEVICE_ATTRIBUTES_GENERAL] = 0x00,
// 	[SPD_MEMORY_TYPE] = 7,
// 	[SPD_MIN_CYCLE_TIME_AT_CAS_MAX] = 60, /* A guess for the tRAC value */
// 	[SPD_MODULE_ATTRIBUTES] = 0x00, /* FIXME later when we figure out. */
// 	[SPD_NUM_BANKS_PER_SDRAM] = 4,
// 	[SPD_PRIMARY_SDRAM_WIDTH] = 16,
// 	[SPD_NUM_DIMM_BANKS] = 1, /* ALIX1.C is 1 bank. */
// 	[SPD_NUM_COLUMNS] = 0x0a,
// 	[SPD_NUM_ROWS] = 13,
// 	[SPD_REFRESH] = 0x02,
// 	[SPD_SDRAM_CYCLE_TIME_2ND] = 60,
// 	[SPD_SDRAM_CYCLE_TIME_3RD] = 75,
// 	[SPD_tRAS] = 42,
// 	[SPD_tRCD] = 15,
// 	[SPD_tRFC] = 72,
// 	[SPD_tRP] = 15,
// 	[SPD_tRRD] = 12,
// };

int spd_read_byte(unsigned int device, unsigned int address)
{
	printk(BIOS_DEBUG, "spd_read_byte dev %02x", device);

	if (device != DIMM0) {
		printk(BIOS_DEBUG, " returns 0xff\n");
		return 0xff;
	}

	printk(BIOS_DEBUG, " addr %02x returns %02x\n",
		address, spdbytes[address]);

	return spdbytes[address];
}

#include "northbridge/amd/lx/pll_reset.c"
#include "lib/generic_sdram.c"
#include "cpu/amd/geode_lx/cpureginit.c"
#include "cpu/amd/geode_lx/syspreinit.c"
#include "cpu/amd/geode_lx/msrinit.c"

/* Early mainboard specific GPIO setup. */
static void mb_gpio_init(void)
{
	/*
	 * Enable LEDs GPIO outputs to light up the leds
	 * This is how the original tinyBIOS sets them after boot.
	 * Info: GPIO_IO_BASE, 0x6100, is only valid before PCI init, so it
	 *       may be used here, but not after PCI Init.
	 * Note: Prior to a certain release, Linux used a hardwired 0x6100 in the
	 *       leds-alix2.c driver. Coreboot dynamically assigns this space,
	 *       so the driver does not work anymore.
	 *       Good workaround: use the newer driver
	 *       Ugly workaround: $ wrmsr 0x5140000C 0xf00100006100
	 *         This resets the GPIO I/O space to 0x6100.
	 *         This may break other things, though.
	 */
	outl(1 << 6, GPIO_IO_BASE + GPIOL_OUTPUT_ENABLE);
	outl(1 << 9, GPIO_IO_BASE + GPIOH_OUTPUT_ENABLE);
	outl(1 << 11, GPIO_IO_BASE + GPIOH_OUTPUT_ENABLE);

	outl(0 << 6, GPIO_IO_BASE + GPIOL_OUTPUT_VALUE); 		/* Led 1 ON  */
	outl(0 << 9, GPIO_IO_BASE + GPIOH_OUTPUT_VALUE);        /* Led 2 ON */
	outl(0 << 11, GPIO_IO_BASE + GPIOH_OUTPUT_VALUE);       /* Led 3 ON */
}

// static void toggle_gpio8_repeatedly(void)
// {
// 	outl(GPIOL_8_SET, GPIO_IO_BASE + GPIOL_OUTPUT_ENABLE);
// 	delay_2_seconds();
// 	outl(GPIOL_8_CLEAR, GPIO_IO_BASE + GPIOL_OUTPUT_VALUE);
// 	delay_2_seconds();
// 	outl(GPIOL_8_SET, GPIO_IO_BASE + GPIOL_OUTPUT_VALUE);
// 	delay_2_seconds();
// 	outl(GPIOL_8_CLEAR, GPIO_IO_BASE + GPIOL_OUTPUT_VALUE);
// 	delay_2_seconds();
// 	outl(GPIOL_8_SET, GPIO_IO_BASE + GPIOL_OUTPUT_VALUE);
// 	delay_2_seconds();
// }

static void set_gpio_high(int gpio_num)
{
	if (gpio_num < 16) {
		outl(1 << gpio_num, GPIO_IO_BASE + GPIOL_OUTPUT_VALUE);
	} else {
		/* GPIO16 - GPIO31 are in GPIOH */
		outl(1 << (gpio_num - 16), GPIO_IO_BASE + GPIOH_OUTPUT_VALUE);
	}
}

// static int pll_locked(void)
// {
//     msr_t m = rdmsr(GLCP_SYS_RSTPLL);
//     /* Bit 25 == LOCK (per datasheet) */
//     return (m.lo & (1u << 25)) ? 1 : 0;
// }

// static void debug_pll_post(void)
// {
//     post_code(pll_locked() ? 0xE0 : 0xE1);
//     delay_2_seconds();
// }

// /* Minimal 8250-compatible register map + CS5536 banks */
// #define UART_BASE      0x3F8   /* or your uart_platform_base() */
// #define RBR_THR_DLL    0x00
// #define IER_DLM        0x01
// #define FCR_IIR        0x02 /* write = FCR, read = IIR */
// #define LCR_BSR        0x03 /* write = LCR, but in CS5536 this address is shared with BSR */
// #define MCR            0x04
// #define LSR            0x05
// #define MSR            0x06
// #define SCR            0x07

// /* CS5536 "native" banks (accessed by writing BSR at LCR/BSR addr) */
// #define BANK0          0x00
// #define BANK2          0x02
// #define BANK3          0x03

// /* In Bank 0: classic 16550 regs; In Bank 2/3: extended regs (EXCR{1,2}, TXFLV, RXFLV, etc.) */
// /* EXCR1 (Bank2 offset 0x02): set EXT_SL=1 to enter extended mode. */
// /* EXCR2 (Bank2 offset 0x04 or Bank3 offset 0x04): PRESL[5:4] select prescaler (00=13, 01=1.625, 11=1.0). */
// #define EXCR1          0x02
// #define EXCR2          0x04
// #define BSR            0x03

// static inline uint8_t uinb(uint16_t off)  { return inb(UART_BASE + off); }
// static inline void    uoutb(uint8_t v, uint16_t off) { outb(v, UART_BASE + off); }

// static void uart_set_bank(uint8_t bank)
// {
//     /* BSR shares I/O offset 0x03. Write BSR to select next access bank. */
//     uoutb(bank, LCR_BSR);
// }

// static void uart_set_extended_mode(void)
// {
//     uart_set_bank(BANK2);
//     uint8_t excr1 = uinb(EXCR1);
//     excr1 |= 0x01;                 /* EXT_SL=1 → extended mode */
//     uoutb(excr1, EXCR1);
//     /* Return to Bank0 for normal 16550 regs */
//     uart_set_bank(BANK0);
//     /* Enable FIFO, clear RX/TX (FCR): bit0=1 FIFO_EN, bit1=RXSR, bit2=TXSR */
//     uoutb(0x07, FCR_IIR);
// }

// static void uart_set_prescaler(uint8_t presl_code)
// {
//     post_code(0x7B);              /* About to set bank */
//     delay_2_seconds();
    
//     uart_set_bank(BANK2);
    
//     post_code(0x7C);              /* Bank set successfully */
//     delay_2_seconds();
    
//     uint8_t excr2 = uinb(EXCR2);  /* Try to read EXCR2 */
    
//     post_code(0x7D);              /* Read EXCR2 successfully */
//     delay_2_seconds();
    
//     excr2 &= ~(0x3 << 4);
//     excr2 |= (presl_code & 0x3) << 4;
    
//     post_code(0x7E);              /* About to write EXCR2 */
//     delay_2_seconds();
    
//     uoutb(excr2, EXCR2);          /* Write EXCR2 */
    
//     post_code(0x7F);              /* Write EXCR2 successful */
//     delay_2_seconds();
    
//     uart_set_bank(BANK0);
    
//     post_code(0x80);              /* Prescaler set complete */
//     delay_2_seconds();
// }

// /* Program a known baud (115200, 8N1) so drain timing is consistent. */
// static void uart_set_115200(void)
// {
//     /* 115200 with PRESL=13 needs Divisor=1 (per table). For other PRESL we keep Divisor=1
//      * because we only care about relative drain time (not exact baud). */
//     uint8_t lcr = uinb(LCR_BSR);
//     uoutb(lcr | 0x80, LCR_BSR);          /* DLAB=1 */
//     uoutb(0x01, RBR_THR_DLL);            /* DLL */
//     uoutb(0x00, IER_DLM);                /* DLM */
//     uoutb(lcr & ~0x80, LCR_BSR);         /* DLAB=0 */
//     uoutb(0x03, LCR_BSR);                /* 8N1 */
//     uoutb(0x10, MCR);                    /* LOOP = 1 (internal loopback), deassert RTS/DTR */
// }

// /* Measure how many delay loops until TX becomes empty after stuffing N bytes.
//    Smaller loop-count → faster drain → higher internal clock. */
// static unsigned uart_drain_loops(unsigned nbytes)
// {
//     post_code(0x81);
//     delay_2_seconds();
    
//     /* Fill TX FIFO with N bytes */
//     volatile unsigned i;
//     for (i = 0; i < nbytes; i++) {
//         unsigned timeout = 0;
//         /* Wait for THR empty (LSR bit5) with timeout */
//         while ((uinb(LSR) & 0x20) == 0) {
//             timeout++;
//             if (timeout > 10000) {      /* Timeout after many loops */
//                 post_code(0xE3);        /* THRE timeout */
//                 delay_2_seconds();
//                 return 0xFFFF;          /* Return error value */
//             }
//         }
//         uoutb(0x55, RBR_THR_DLL);
//     }

//     post_code(0x82);
//     delay_2_seconds();

//     /* Now wait for TEMT (LSR bit6) = 1 with timeout */
//     unsigned loops = 0;
//     while ((uinb(LSR) & 0x40) == 0) {
//         volatile int delay_count;
//         for (delay_count = 0; delay_count < 100; delay_count++);
//         loops++;
//         if (loops > 5000) {             /* Much shorter timeout */
//             post_code(0xE4);            /* TEMT timeout */
//             delay_2_seconds();
//             return 0xFFFF;              /* Return error value */
//         }
//     }
    
//     post_code(0x83);
//     delay_2_seconds();
//     return loops;
// }

// struct presl_result { uint8_t code; const char *name; unsigned loops; };

// static void uart_prescaler_probe(void)
// {
//     post_code(0x76);
//     delay_2_seconds();
    
//     /* Enter extended mode, set 115200, and loopback. */
//     uart_set_extended_mode();
//     uart_set_115200();

//     struct presl_result r[3] = {
//         {1, "1.625", 0},
//         {3, "1.0",   0},
//     };

//     post_code(0x77);
//     delay_2_seconds();

// 	volatile int i;
//     for (i = 0; i < 3; i++) {
//         uart_set_prescaler(r[i].code);
//         /* TX 32 bytes to measure drain time difference. */
//         r[i].loops = uart_drain_loops(32);
        
//         /* Post intermediate results */
//         post_code(0x78 + i);  /* 0x78, 0x79, 0x7A for each prescaler test */
//         delay_2_seconds();
//     }

//     /* Expect r[0] >> r[1] >= 6×; and r[2] fastest. Big spread means the 24 MHz UART clock is alive. */
//     if (r[0].loops > r[1].loops * 6 && r[1].loops > r[2].loops) {
//         post_code(0xA2); /* UART clock/prescaler behaves → 48/24 MHz path good */
//     } else {
//         post_code(0xE2); /* No spread → clock path/mux/gate problem */
//     }
    
//     delay_2_seconds();
// }

#include <cpu/intel/romstage.h>
void main(unsigned long bist)
{
	static const struct mem_controller memctrl[] = {
        {.channel0 = {DIMM0}},
    };
    
    SystemPreInit();
    post_code(0x0A);
	delay_2_seconds();

    msr_init();
    post_code(0x0B);
	delay_2_seconds();

    cs5536_early_setup();
    post_code(0x14);
	delay_2_seconds();

	// toggle_gpio8_repeatedly();
	// delay_2_seconds();
    /* NOTE: Must do this AFTER cs5536_early_setup()!
	 * It is counting on some early MSR setup for the CS5536. 
	 */
	cs5536_setup_onchipuart(1);
	post_code(0x17);
	delay_2_seconds();

	// uart_prescaler_probe(); 

	mb_gpio_init();
	post_code(0x18);
	delay_2_seconds();

	console_init();
	post_code(0x32);
	delay_2_seconds();
	set_gpio_high(6);

	/* Halt if there was a built in self test failure */
	report_bist_failure(bist);
	post_code(0x35);

	pll_reset();

	// debug_pll_post();

	cpuRegInit(0, DIMM0, DIMM1, DRAM_TERMINATED);
	post_code(0x40);
	delay_2_seconds();

	sdram_initialize(1, memctrl);
	post_code(0x4D);
	delay_2_seconds();
	set_gpio_high(25);

	/* Switch from Cache as RAM to real RAM.
	 *
	 * There are two ways we could think about this.
	 *
	 * 1. If we are using the romstage.inc ROMCC way, the stack is
	 * going to be re-setup in the code following this code.  Just
	 * wbinvd the stack to clear the cache tags.  We don't care
	 * where the stack used to be.
	 *
	 * 2. This file is built as a normal .c -> .o and linked in
	 * etc.  The stack might be used to return etc.  That means we
	 * care about what is in the stack.  If we are smart we set
	 * the CAR stack to the same location as the rest of
	 * coreboot. If that is the case we can just do a wbinvd.
	 * The stack will be written into real RAM that is now setup
	 * and we continue like nothing happened.  If the stack is
	 * located somewhere other than where LB would like it, you
	 * need to write some code to do a copy from cache to RAM
	 *
	 * We use method 1 on Norwich and on this board too.
	 */
	post_code(0x4E);
	delay_2_seconds();
	// printk(BIOS_ERR, "POST 02\n");

	__asm__("wbinvd\n");
	post_code(0x4F);
	delay_2_seconds();
	//printk(BIOS_ERR, "Past wbinvd\n");
	set_gpio_high(27);

	/* We are finding the return does not work on this board. Explicitly
	 * call the label that is after the call to us. This is gross, but
	 * sometimes at this level it is the only way out.
	 */
	done_cache_as_ram_main();
}
