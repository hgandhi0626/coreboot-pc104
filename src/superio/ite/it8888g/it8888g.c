/*
 * ITE IT8888G PCI–ISA bridge init
 *
 * Programs:
 *   - 6 Positively Decoded I/O spaces:
 *       0: 0x0100 / 128B
 *       1: 0x0180 / 64B
 *       2: 0x01C0 / 32B
 *       3: 0x0200 / 128B
 *       4: 0x0300 / 64B
 *       5: 0x0340 / 32B
 *   - 2 Positively Decoded Memory spaces:
 *       0: 0x0C8000 / 32KB
 *       1: 0x0D0000 / 64KB
 *   - I/O recovery times:
 *       8-bit  = 7.5 BCLK
 *       16-bit = 5.5 BCLK
 *
 * These match the "ISA I/O and Memory Configuration" screen
 * from the original XpressROM BIOS for the MSM800XEV.
 */

#include <device/device.h>
#include <device/pci.h>
#include <device/pci_ids.h>
#include <console/console.h>

#define IT8888G_VENDOR_ID          0x1283
#define IT8888G_DEVICE_ID          0x8888

/* PCI config offsets */
#define IT8888_CFG_COMMAND         0x04
#define IT8888_CFG_ISA_TIMING      0x50
#define IT8888_CFG_IO_SPACE0       0x58  /* IO_Space_0 */
#define IT8888_CFG_IO_SPACEn(n)    (IT8888_CFG_IO_SPACE0 + 4 * (n))
#define IT8888_CFG_MEM_SPACE0      0x70  /* Memory_Space_0 */
#define IT8888_CFG_MEM_SPACEn(n)   (IT8888_CFG_MEM_SPACE0 + 4 * (n))

/* Common field encodings (from datasheet) */

/* Decoding speed for I/O & memory spaces (bits 30:29) */
#define IT8888_DEC_SPEED_SUB       0
#define IT8888_DEC_SPEED_SLOW      1
#define IT8888_DEC_SPEED_MEDIUM    2
#define IT8888_DEC_SPEED_FAST      3

/* I/O window size encoding (bits 26:24) */
#define IT8888_IOSZ_1B             0
#define IT8888_IOSZ_2B             1
#define IT8888_IOSZ_4B             2
#define IT8888_IOSZ_8B             3
#define IT8888_IOSZ_16B            4
#define IT8888_IOSZ_32B            5
#define IT8888_IOSZ_64B            6
#define IT8888_IOSZ_128B           7

/* Memory window size encoding (bits 26:24) */
#define IT8888_MEMSZ_16K           0
#define IT8888_MEMSZ_32K           1
#define IT8888_MEMSZ_64K           2
#define IT8888_MEMSZ_128K          3
#define IT8888_MEMSZ_256K          4
#define IT8888_MEMSZ_512K          5
#define IT8888_MEMSZ_1M            6
#define IT8888_MEMSZ_2M            7

/* Helper to build IO_Space_n value */
static u32 it8888g_make_io_space(u16 base, u8 size_code, u8 speed_code)
{
    /*
     * Cfg_5Ch / 60h / 64h / 68h / 6Ch:
     * <31>    Enable
     * <30:29> Decoding Speed
     * <28>    Alias Enable (0 = fully decode A15..10)
     * <27>    Reserved
     * <26:24> Size (1..128 bytes)
     * <23:16> Reserved
     * <15:0>  Base Address A[15:0]
     */
    u32 val = 0;

    val |= 1u << 31;               /* enable */
    val |= ((u32)speed_code & 0x3u) << 29;
    val |= ((u32)size_code  & 0x7u) << 24;
    val |= (u32)base;              /* A15..A0; upper bits implied 0 */

    return val;
}

/* Helper to build Memory_Space_n value */
static u32 it8888g_make_mem_space(u32 base, u8 size_code, u8 speed_code)
{
    /*
     * Cfg_70h / 74h / 78h / 7Ch:
     * <31>    Enable
     * <30:29> Decoding Speed
     * <28:27> Reserved
     * <26:24> Size (16KB..2MB)
     * <23:16> High page A[31:24]
     * <15:0>  Low base A[23:8]; bits[5:0] forced 0
     *
     * We only use addresses < 16MB, so A[31:24] = 0.
     */
    u32 val = 0;
    u8  high = (base >> 24) & 0xff;
    u16 low  = (base >> 8)  & 0xffff;  /* A23..A8 */

    val |= 1u << 31;                     /* enable */
    val |= ((u32)speed_code & 0x3u) << 29;
    val |= ((u32)size_code  & 0x7u) << 24;
    val |= ((u32)high) << 16;
    val |= (u32)low;

    return val;
}

static void it8888g_program_isa_windows(struct device *dev)
{
    /* I/O mapped to ISA – from XpressROM screen */

    /* I/O Range-0: 0x0100 / 128 bytes */
    pci_write_config32(dev, IT8888_CFG_IO_SPACEn(0),
        it8888g_make_io_space(0x0100, IT8888_IOSZ_128B,
                     IT8888_DEC_SPEED_MEDIUM));

    /* I/O Range-1: 0x0180 / 64 bytes */
    pci_write_config32(dev, IT8888_CFG_IO_SPACEn(1),
        it8888g_make_io_space(0x0180, IT8888_IOSZ_64B,
                     IT8888_DEC_SPEED_MEDIUM));

    /* I/O Range-2: 0x01C0 / 32 bytes */
    pci_write_config32(dev, IT8888_CFG_IO_SPACEn(2),
        it8888g_make_io_space(0x01C0, IT8888_IOSZ_32B,
                     IT8888_DEC_SPEED_MEDIUM));

    /* I/O Range-3: 0x0200 / 128 bytes */
    pci_write_config32(dev, IT8888_CFG_IO_SPACEn(3),
        it8888g_make_io_space(0x0200, IT8888_IOSZ_128B,
                     IT8888_DEC_SPEED_MEDIUM));

    /* I/O Range-4: 0x0300 / 64 bytes */
    pci_write_config32(dev, IT8888_CFG_IO_SPACEn(4),
        it8888g_make_io_space(0x0300, IT8888_IOSZ_64B,
                     IT8888_DEC_SPEED_MEDIUM));

    /* I/O Range-5: 0x0340 / 32 bytes */
    pci_write_config32(dev, IT8888_CFG_IO_SPACEn(5),
        it8888g_make_io_space(0x0340, IT8888_IOSZ_32B,
                     IT8888_DEC_SPEED_MEDIUM));
}

static void it8888g_program_mem_windows(struct device *dev)
{
    /* Memory mapped to ISA – from XpressROM screen */

    /* Mem Range-0: 32KB @ 0x0C8000 */
    pci_write_config32(dev, IT8888_CFG_MEM_SPACEn(0),
        it8888g_make_mem_space(0x0C8000, IT8888_MEMSZ_32K,
                      IT8888_DEC_SPEED_MEDIUM));

    /* Mem Range-1: 64KB @ 0x0D0000 */
    pci_write_config32(dev, IT8888_CFG_MEM_SPACEn(1),
        it8888g_make_mem_space(0x0D0000, IT8888_MEMSZ_64K,
                      IT8888_DEC_SPEED_MEDIUM));

    /* Mem Range-2/3 remain disabled (all zero) */
}

/* Program I/O recovery times to match BIOS:
 *   8-bit  = 7.5 BCLK (bits 9:8 = 10b)
 *   16-bit = 5.5 BCLK (bits 11:10 = 10b)
 * See Cfg_50h description in datasheet.
 */
static void it8888g_program_timing(struct device *dev)
{
    u32 val = pci_read_config32(dev, IT8888_CFG_ISA_TIMING);

    /* Clear existing recovery fields */
    val &= ~((0x3u << 8) | (0x3u << 10));

    /* 16-bit I/O recovery = 5.5 BCLK (10b) */
    val |= (2u << 10);

    /* 8-bit I/O recovery = 7.5 BCLK (10b) */
    val |= (2u << 8);

    pci_write_config32(dev, IT8888_CFG_ISA_TIMING, val);
}

static void it8888g_enable(struct device *dev)
{
    u16 vendor, device_id;
    u16 cmd;

    vendor    = pci_read_config16(dev, PCI_VENDOR_ID);
    device_id = pci_read_config16(dev, PCI_DEVICE_ID);

    if (vendor != IT8888G_VENDOR_ID || device_id != IT8888G_DEVICE_ID) {
        printk(BIOS_ERR, "IT8888G: unexpected PCI IDs %04x:%04x\n",
               vendor, device_id);
        return;
    }

    /* Enable I/O, MEM and Bus Master in PCI command register */
    cmd = pci_read_config16(dev, IT8888_CFG_COMMAND);
    cmd |= PCI_COMMAND_IO | PCI_COMMAND_MEMORY | PCI_COMMAND_MASTER;
    pci_write_config16(dev, IT8888_CFG_COMMAND, cmd);

    printk(BIOS_INFO, "IT8888G: PCI command = 0x%04x\n", cmd);

    it8888g_program_isa_windows(dev);
    it8888g_program_mem_windows(dev);
    it8888g_program_timing(dev);

    printk(BIOS_INFO,
           "IT8888G: ISA I/O & memory windows configured "
           "(I/O 0x0100–0x035F, MEM 0x0C8000 & 0x0D0000)\n");
}

static struct device_operations it8888g_ops = {
    .read_resources   = pci_dev_read_resources,
    .set_resources    = pci_dev_set_resources,
    .enable           = it8888g_enable,
};

static const struct pci_driver it8888g_driver __pci_driver = {
    .ops    = &it8888g_ops,
    .vendor = IT8888G_VENDOR_ID,
    .device = IT8888G_DEVICE_ID,
};
