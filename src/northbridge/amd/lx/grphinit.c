/*
 * This file is part of the coreboot project.
 *
 * Copyright (C) 2007 Advanced Micro Devices, Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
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

#include <arch/io.h>
#include <stdint.h>
#include <cpu/amd/vr.h>
#include <console/console.h>
#include <cpu/amd/lxdef.h>
#include <cpu/x86/msr.h>
#include <stdlib.h>

void geodelx_vga_msr_init(void);
void graphics_init(void);

struct msrinit {
	u32 msrnum;
	msr_t msr;
};

static void geodelx_program_panel(void)
{
    u16 type, opt;
    u16 idx;

    /* ---- FP_TYPE: choose panel characteristics ----
     * Use your LCD panel’s resolution and bus width here.
     * Example below assumes:
     *   - TFT panel
     *   - 800x600
     *   - 18-bit bus
     *   - 1 pixel per clock
     *   - color
     *   - 60 Hz refresh
     *
     * Replace FP_RES_8X6 / FP_WIDTH_18 / FP_REF_60 as needed
     * to match the timing in the panel datasheet / MSM800 manual §7.2.
     */

    type = CFP_TYPE_TFT        /* panel type: TFT                     */
         | CFP_RES_6X4         /* or FP_RES_10X7, FP_RES_12X10, …     */
         | CFP_BUS_1PPC        /* 1 pixel per clock                   */
		 | CFP_HPOL_HGL		/* HSYNC active low*/
		 | CFP_VPOL_HGL		/* VSYNC active low*/
         | CFP_REF_60;         /* 60 Hz refresh                       */

    idx = (VRC_VG << 8) | VG_FP_TYPE;
    vrWrite(idx, type);

    /* ---- FP_OPTION: clock gating and power seq ----
     * Start with the “non-inverted, active-during-active,
     *  32 ms step delay” defaults, then adjust if your panel
     *  requires different polarities or timing.
     */

    opt = FP_OPT_SCLK_NORMAL      /* SHFTCLK not inverted            */
        | FP_OPT_SCLK_ACT_FREE  /* SHFTCLK only during active      */
        | FP_OPT_LP_ACT_FREE    /* LP only during active           */
        | FP_OPT_LDE_POL_LGH      /* LDE normally low, active high   */
        | FP_OPT_PWR_DLY_32MS;    /* 32 ms per power-seq step        */

    idx = (VRC_VG << 8) | VG_FP_OPTION;
    vrWrite(idx, opt);
}


static const struct msrinit geodelx_vga_msr[] = {
	/* Enable the GLIU Memory routing to the hardware
	* PDID1 : Port 4, GLIU0
	* PBASE : 0x000A0
	* PMASK : 0xFFFE0
	*/
	{.msrnum = MSR_GLIU0_BASE4, {.lo = 0x0a0fffe0, .hi = 0x80000000}},
	/* Enable the GLIU IO Routing
	* IDID  : Port 4, GLIU0
	* IBASE : 0x003c0
	* IMASK : 0xffff0
	*/
	{.msrnum = GLIU0_IOD_BM_0,  {.lo = 0x3c0ffff0, .hi = 0x80000000}},
	/* Enable the GLIU IO Routing
	* IDID  : Port 4, GLIU0
	* IBASE : 0x003d0
	* IMASK : 0xffff0
	*/
	{.msrnum = GLIU0_IOD_BM_1,  {.lo = 0x3d0ffff0, .hi = 0x80000000}},
};

void geodelx_vga_msr_init(void)
{
	int i;
	for (i = 0; i < ARRAY_SIZE(geodelx_vga_msr); i++)
		wrmsr(geodelx_vga_msr[i].msrnum, geodelx_vga_msr[i].msr);
}

// static void setup_dotpll_for_640x480(void)
// {
//     msr_t msr;
    
//     printk(BIOS_DEBUG, "Setting up DOTPLL for 640x480@60Hz (25.175 MHz)...\n");
    
//     // Read current value
//     msr = rdmsr(GLCP_DOTPLL);
//     printk(BIOS_DEBUG, "DOTPLL before: hi=0x%08x lo=0x%08x\n", msr.hi, msr.lo);
    
//     // Set new divisors with RESET asserted
//     msr.hi = 0x000000D7;  // MDIV=0, NDIV=13, PDIV=7
//     msr.lo = 0x00000001;  // Set DOTRESET bit
//     wrmsr(GLCP_DOTPLL, msr);
//     printk(BIOS_DEBUG, "DOTPLL: Set RESET bit with divisors\n");
    
//     // IMMEDIATELY clear RESET to allow PLL to start locking
//     msr.lo = 0x00000000;  // Clear DOTRESET bit
//     wrmsr(GLCP_DOTPLL, msr);
//     printk(BIOS_DEBUG, "DOTPLL: Cleared RESET bit, waiting for lock...\n");
    
//     // NOW wait for LOCK after reset is cleared
//     int timeout = 10000;
//     while (timeout--) {
//         msr = rdmsr(GLCP_DOTPLL);
//         if (msr.lo & 0x02000000) {  // LOCK bit
//             printk(BIOS_DEBUG, "DOTPLL: LOCKED after %d iterations\n", 10000 - timeout);
//             break;
//         }
//     }
    
//     if (!(msr.lo & 0x02000000)) {
//         printk(BIOS_DEBUG, "DOTPLL: Failed to lock!\n");
//     }
    
//     // Final verification
//     msr = rdmsr(GLCP_DOTPLL);
//     printk(BIOS_DEBUG, "DOTPLL after: hi=0x%08x lo=0x%08x\n", msr.hi, msr.lo);
    
//     unsigned mdiv = (msr.hi >> 12) & 0x7;
//     unsigned ndiv = (msr.hi >> 4) & 0xFF;
//     unsigned pdiv = msr.hi & 0xF;
//     unsigned long fout_khz = (14318 * (ndiv + 1)) / ((mdiv + 1) * (pdiv + 1));
    
//     printk(BIOS_DEBUG, "DOTPLL: MDIV=%u NDIV=%u PDIV=%u -> %lu.%03lu MHz\n",
//            mdiv, ndiv, pdiv, fout_khz / 1000, fout_khz % 1000);
// }

// Dump DOTPLL MSR (GLCP_DOTPLL = 0x0000180a) to verify lock and divisors
// static void dump_dotpll_status(void)
// {
//     msr_t msr = rdmsr(GLCP_DOTPLL);
//     bool locked = (msr.lo & 0x02000000) != 0;

//     printk(BIOS_DEBUG, "GLCP_DOTPLL MSR readback: hi=0x%08x lo=0x%08x\n", msr.hi, msr.lo);
//     printk(BIOS_DEBUG, "DOTPLL LOCK bit (bit 25): %s\n", locked ? "SET" : "NOT SET");

//     // Extract divisor fields per datasheet
//     // MDIV: bits 46:44 (in msr.hi bits 14:12)
//     // NDIV: bits 43:36 (in msr.hi bits 11:4)
//     // PDIV: bits 35:32 (in msr.hi bits 3:0)
//     unsigned mdiv = (msr.hi >> 12) & 0x7;
//     unsigned ndiv = (msr.hi >> 4) & 0xFF;
//     unsigned pdiv = msr.hi & 0xF;
    
//     printk(BIOS_DEBUG, "DOTPLL divisors: MDIV=%u NDIV=%u PDIV=%u\n", mdiv, ndiv, pdiv);
    
//     // Extract other control bits
//     bool div4 = (msr.hi >> 16) & 0x1;       // bit 48
//     bool halfpix = (msr.lo >> 24) & 0x1;    // bit 24
//     bool bypass = (msr.lo >> 15) & 0x1;     // bit 15
//     bool pd = (msr.lo >> 14) & 0x1;         // bit 14 (power down)
//     bool capen = (msr.lo >> 13) & 0x1;      // bit 13
//     bool dotreset = msr.lo & 0x1;           // bit 0
    
//     printk(BIOS_DEBUG, "DOTPLL control: DIV4=%u HALFPIX=%u BYPASS=%u PD=%u CAPEN=%u DOTRESET=%u\n",
//            div4, halfpix, bypass, pd, capen, dotreset);
    
//     // Calculate output frequency using formula from datasheet:
//     // Fout = Fin * (NDIV + 1) / ((MDIV + 1) * (PDIV + 1))
//     // Assuming Fin = 14.31818 MHz (standard reference clock)
//     unsigned long fin_khz = 48000;  // 14.31818 MHz in kHz
//     unsigned long fout_khz;
    
//     if (bypass) {
//         fout_khz = fin_khz;
//         printk(BIOS_DEBUG, "DOTPLL in BYPASS mode, Fout = Fin = %lu.%03lu MHz\n",
//                fout_khz / 1000, fout_khz % 1000);
//     } else {
//         fout_khz = (fin_khz * (ndiv + 1)) / ((mdiv + 1) * (pdiv + 1));
//         if (div4) {
//             fout_khz /= 4;
//         }
//         printk(BIOS_DEBUG, "DOTPLL calculated frequency: %lu.%03lu MHz\n",
//                fout_khz / 1000, fout_khz % 1000);
        
//         // Check if this matches expected pixel clock for 640x480@60Hz (25.175 MHz)
//         unsigned long expected_khz = 25175;
//         long diff_khz = (long)fout_khz - (long)expected_khz;
//         if (diff_khz < 0) diff_khz = -diff_khz;
        
//         if (diff_khz < 500) {  // within 0.5 MHz tolerance
//             printk(BIOS_DEBUG, "DOTPLL frequency matches 640x480@60Hz (25.175 MHz) ✓\n");
//         } else {
//             printk(BIOS_WARNING, "DOTPLL frequency differs from expected 25.175 MHz by %ld.%03ld MHz\n",
//                    diff_khz / 1000, diff_khz % 1000);
//         }
//     }
    
//     // Display reset value for comparison
//     printk(BIOS_DEBUG, "DOTPLL reset value should be: hi=0x000000D7 lo=0x02000000\n");
//     if (msr.hi == 0x000000D7 && msr.lo == 0x02000000) {
//         printk(BIOS_DEBUG, "DOTPLL is at RESET value (25.0565 MHz for VGA)\n");
//     }
// }

// Dump DOTPLL MSR (GLCP_DOTPLL = 0x0000180a) to verify lock and divisors
static void dump_dotpll_status(void)
{
    msr_t msr = rdmsr(GLCP_DOTPLL);

    printk(BIOS_DEBUG, "========== GLCP_DOTPLL MSR DUMP ==========\n");
    printk(BIOS_DEBUG, "Raw value: hi=0x%08x lo=0x%08x\n", msr.hi, msr.lo);
    
    // Bits 63:49 - Reserved
    printk(BIOS_DEBUG, "[63:49] RSVD: 0x%04x\n", (msr.hi >> 17) & 0x7FFF);
    
    // Bit 48 - DIV4
    bool div4 = (msr.hi >> 16) & 0x1;
    printk(BIOS_DEBUG, "[48]    DIV4: %u (Divide by 4: %s)\n", 
           div4, div4 ? "ENABLED" : "DISABLED");
    
    // Bit 47 - Reserved
    printk(BIOS_DEBUG, "[47]    RSVD: %u\n", (msr.hi >> 15) & 0x1);
    
    // Bits 46:44 - MDIV (Input Clock Divisor)
    unsigned mdiv = (msr.hi >> 12) & 0x7;
    printk(BIOS_DEBUG, "[46:44] MDIV: %u (Input divisor = %u)\n", mdiv, mdiv + 1);
    
    // Bits 43:36 - NDIV (Dot Clock PLL Divisor)
    unsigned ndiv = (msr.hi >> 4) & 0xFF;
    printk(BIOS_DEBUG, "[43:36] NDIV: %u (PLL multiplier = %u)\n", ndiv, ndiv + 1);
    
    // Bits 35:32 - PDIV (Post Scaler Divisor)
    unsigned pdiv = msr.hi & 0xF;
    printk(BIOS_DEBUG, "[35:32] PDIV: %u (Post divisor = %u)\n", pdiv, pdiv + 1);
    
    // Bits 31:26 - SWFLAGS (Software Flags)
    unsigned swflags = (msr.lo >> 26) & 0x3F;
    printk(BIOS_DEBUG, "[31:26] SWFLAGS: 0x%02x\n", swflags);
    
    // Bit 25 - LOCK (Read Only)
    bool locked = (msr.lo >> 25) & 0x1;
    printk(BIOS_DEBUG, "[25]    LOCK: %u (%s)\n", locked, locked ? "LOCKED" : "NOT LOCKED");
    
    // Bit 24 - HALFPIX
    bool halfpix = (msr.lo >> 24) & 0x1;
    printk(BIOS_DEBUG, "[24]    HALFPIX: %u (Half pixel mode: %s)\n", 
           halfpix, halfpix ? "ENABLED" : "DISABLED");
    
    // Bits 23:16 - Reserved
    printk(BIOS_DEBUG, "[23:16] RSVD: 0x%02x\n", (msr.lo >> 16) & 0xFF);
    
    // Bit 15 - BYPASS
    bool bypass = (msr.lo >> 15) & 0x1;
    printk(BIOS_DEBUG, "[15]    BYPASS: %u (PLL bypass: %s)\n", 
           bypass, bypass ? "BYPASSED" : "ACTIVE");
    
    // Bit 14 - PD (Power Down)
    bool pd = (msr.lo >> 14) & 0x1;
    printk(BIOS_DEBUG, "[14]    PD: %u (Power down: %s)\n", 
           pd, pd ? "POWERED DOWN" : "POWERED UP");
    
    // Bit 13 - CAPEN (Capacitor Enable)
    bool capen = (msr.lo >> 13) & 0x1;
    printk(BIOS_DEBUG, "[13]    CAPEN: %u (External cap: %s)\n", 
           capen, capen ? "ENABLED" : "DISABLED");
    
    // Bits 12:10 - Reserved
    printk(BIOS_DEBUG, "[12:10] RSVD: 0x%x\n", (msr.lo >> 10) & 0x7);
    
    // Bits 9:1 - Reserved
    printk(BIOS_DEBUG, "[9:1]   RSVD: 0x%03x\n", (msr.lo >> 1) & 0x1FF);
    
    // Bit 0 - DOTRESET
    bool dotreset = msr.lo & 0x1;
    printk(BIOS_DEBUG, "[0]     DOTRESET: %u (Dot clock reset: %s)\n", 
           dotreset, dotreset ? "ASSERTED" : "RELEASED");
    
    printk(BIOS_DEBUG, "==========================================\n");
    
    // Calculate output frequency
    // Fout = Fin * (NDIV + 1) / ((MDIV + 1) * (PDIV + 1))
    unsigned long fin_khz = 48000;  // 48 MHz reference clock
    unsigned long fout_khz;
    
    if (bypass) {
        fout_khz = fin_khz;
        printk(BIOS_DEBUG, "DOTPLL in BYPASS mode: Fout = %lu.%03lu MHz\n",
               fout_khz / 1000, fout_khz % 1000);
    } else {
        fout_khz = (fin_khz * (ndiv + 1)) / ((mdiv + 1) * (pdiv + 1));
        if (div4) {
            fout_khz /= 4;
        }
        if (halfpix) {
            printk(BIOS_DEBUG, "HALFPIX mode: VOP clock = %lu.%03lu MHz, DC/VP clock = %lu.%03lu MHz\n",
                   fout_khz / 1000, fout_khz % 1000,
                   fout_khz / 2000, (fout_khz / 2) % 1000);
        } else {
            printk(BIOS_DEBUG, "Calculated DOTPLL frequency: %lu.%03lu MHz\n",
                   fout_khz / 1000, fout_khz % 1000);
        }
        
        // Check against expected 25.175 MHz for 640x480@60Hz
        unsigned long expected_khz = 25175;
        long diff_khz = (long)fout_khz - (long)expected_khz;
        if (diff_khz < 0) diff_khz = -diff_khz;
        
        if (diff_khz < 500) {
            printk(BIOS_DEBUG, "✓ Frequency matches 640x480@60Hz (25.175 MHz)\n");
        } else {
            printk(BIOS_DEBUG, "△ Frequency differs from 25.175 MHz by %ld.%03ld MHz\n",
                   diff_khz / 1000, diff_khz % 1000);
        }
    }
    
    printk(BIOS_DEBUG, "==========================================\n");
}

// static void fix_dotpll(void)
// {
//     msr_t msr;
    
//     printk(BIOS_DEBUG, "Fixing DOTPLL after VSA misconfiguration...\n");
    
//     msr.hi = 0x000000D7;  // Correct divisors: MDIV=0, NDIV=13, PDIV=7
//     msr.lo = 0x00000001;  // DOTRESET=1, everything else cleared
//     wrmsr(GLCP_DOTPLL, msr);
//     printk(BIOS_DEBUG, "DOTPLL: Set DOTRESET with correct divisors\n");
    
//     // "read the register until the LOCK bit goes active"
//     int timeout = 10000;
//     while (timeout--) {
//         msr = rdmsr(GLCP_DOTPLL);
//         if (msr.lo & 0x02000000) {  // LOCK bit 25
//             printk(BIOS_DEBUG, "DOTPLL: LOCKED with DOTRESET active after %d iterations\n", 
//                    10000 - timeout);
//             break;
//         }
//     }
    
//     // "write the register with the same DIV settings and with the DOTRESET bit clear"
//     msr.hi = 0x000000D7;  // Same divisors
//     msr.lo = 0x00000000;  // Clear DOTRESET
//     wrmsr(GLCP_DOTPLL, msr);
//     printk(BIOS_DEBUG, "DOTPLL: Cleared DOTRESET, PLL active\n");
    
//     // Verify final state
//     msr = rdmsr(GLCP_DOTPLL);
//     printk(BIOS_DEBUG, "DOTPLL final: hi=0x%08x lo=0x%08x (LOCK=%s)\n",
//            msr.hi, msr.lo, (msr.lo & 0x02000000) ? "YES" : "NO");
// }

 /*
  * This function mirrors the Graphics_Init routine in GeodeROM.
  */
void graphics_init(void)
{
	uint16_t wClassIndex, wData, res;

	/* SoftVG initialization */
	printk(BIOS_DEBUG, "Graphics init...\n");

	geodelx_vga_msr_init();
	geodelx_program_panel();

	/* Set PLL reference clock to 48 MHz */
    wClassIndex = (VRC_VG << 8) + VG_PLL_REF;
    wData = PLL_48MHZ;
    vrWrite(wClassIndex, wData);
    printk(BIOS_DEBUG, "Set VG_PLL_REF to PLL_48MHZ (0x%04x)\n", wData);

	/* Call SoftVG with the main configuration parameters. */
	/* NOTE: SoftVG expects the memory size to be given in 2MB blocks */

	wClassIndex = (VRC_VG << 8) + VG_CONFIG;

	/*
	 * Graphics Driver Enabled (13)                         0, NO (lets BIOS controls the GP)
	 * External Monochrome Card Support(12)         0, NO
	 * Controller Priority Select(11)                       1, Primary
	 * Display Select(10:8)                                         0x0, CRT
	 * Graphics Memory Size(7:1)                            CONFIG_VIDEO_MB >> 1,
	 *                                                                                      defined in devicetree.cb
	 * PLL Reference Clock Bypass(0)                        0, Default
	 */

	/* Video RAM has to be given in 2MB chunks
	 *   the value is read @ 7:1 (value in 7:0 looks like /2)
	 *   so we can add the real value in megabytes
	 */

	wData = VG_CFG_DRIVER | VG_CFG_PRIORITY | VG_CFG_DSSIM |
			VG_CFG_DSPAN | (CONFIG_VIDEO_MB & VG_MEM_MASK);
	vrWrite(wClassIndex, wData);

    res = vrRead(wClassIndex);
    printk(BIOS_DEBUG, "VRC_VG value: 0x%04x\n", res);
	printk(BIOS_DEBUG, "DOTPLL dump after VG_CONFIG write\n");
	dump_dotpll_status();
	
	// fix_dotpll();

	// dump_dotpll_status();
}
