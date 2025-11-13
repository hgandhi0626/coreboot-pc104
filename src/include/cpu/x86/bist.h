#ifndef CPU_X86_BIST_H
#define CPU_X86_BIST_H

static void delay_2_seconds(void)
{
    volatile int i;
    /* Approximate 5 second delay (adjust multiplier based on CPU speed) */
    for (i = 0; i < 0x50; i++);  /* ~5 seconds on typical Geode LX */
}

static void report_bist_failure(u32 bist)
{
	post_code(0x33);
	delay_2_seconds();
	if (bist != 0) {
		post_code(0xFF);
		delay_2_seconds();
		printk(BIOS_EMERG, "BIST failed: %08x", bist);
		die("\n");
	}
	post_code(0x34);
	delay_2_seconds();
}

#endif /* CPU_Xf86_BIST_H */
