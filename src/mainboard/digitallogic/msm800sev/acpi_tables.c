#include <console/console.h>
#include <string.h>
#include <arch/acpi.h>
#include <arch/ioapic.h>
#include <device/device.h>
#include <device/pci.h>

unsigned long acpi_fill_madt(unsigned long current)
{
    /* Geode LX: Create single CPU entry */
    current += acpi_create_madt_lapic((acpi_madt_lapic_t *)current, 0, 0);
    return current;
}

unsigned long acpi_fill_mcfg(unsigned long current)
{
    /* No PCIe on Geode LX */
    return current;
}

// unsigned long acpi_fill_slit(unsigned long current)
// {
//     return current;
// }

// unsigned long acpi_fill_srat(unsigned long current)
// {
//     return current;
// }

// unsigned long acpi_fill_ssdt(unsigned long current)
// {
//     return current;
// }

void acpi_create_fadt(acpi_fadt_t *fadt, acpi_facs_t *facs, void *dsdt)
{
    acpi_header_t *header = &(fadt->header);

    memset((void *)fadt, 0, sizeof(acpi_fadt_t));
    memcpy(header->signature, "FACP", 4);
    header->length = sizeof(acpi_fadt_t);

    /* Use ACPI revision 3 (good compatibility for ACPI 2.0+) */
    header->revision = 3;

    memcpy(header->oem_id, OEM_ID, 6);
    memcpy(header->oem_table_id, ACPI_TABLE_CREATOR, 8);
    memcpy(header->asl_compiler_id, ASLC, 4);
    header->asl_compiler_revision = 1;

    fadt->firmware_ctrl = (u32)facs;
    fadt->dsdt = (u32)dsdt;
    fadt->preferred_pm_profile = PM_DESKTOP;

    #define WORKING_PM1A_EVT_ADDR   0x00009C00U
    #define WORKING_PM1A_CTRL_ADDR  0x00009C28U
    #define WORKING_PM1B_EVT_ADDR   0x00000000U
    #define WORKING_PM1B_CTRL_ADDR  0x00000000U
    #define WORKING_PM2_CTRL_ADDR   0x00009C0CU

    #define WORKING_PM1_EVT_LEN     0x04U
    #define WORKING_PM1_CTRL_LEN    0x02U
    #define WORKING_PM2_CTRL_LEN    0x02U

    /* Optional: if you can read exact values from working FADT, use them.
    Example defaults that match many Geode/CS5536 setups: */
    #define WORKING_SCI_IRQ         9  /* if known set e.g. 9 or 10 */
    #define WORKING_SMI_CMD_PORT    0x0000U
    #define WORKING_ACPI_ENABLE     0x0000U
    #define WORKING_ACPI_DISABLE    0x0000U
    #define WORKING_PREFERRED_PM    0x00U
    #define WORKING_IAPC_BOOT_ARCH  0x0001U
    #define WORKING_FADT_FLAGS      0x0000U

    /* --- Insert BEFORE checksum computation --- */
    fadt->pm1a_evt_blk    = (u32)WORKING_PM1A_EVT_ADDR;
    fadt->pm1_evt_len   = (u8) WORKING_PM1_EVT_LEN;
    fadt->pm1a_cnt_blk  = (u32)WORKING_PM1A_CTRL_ADDR;
    fadt->pm1_cnt_len = (u8) WORKING_PM1_CTRL_LEN;

    fadt->pm1b_evt_blk    = (u32)WORKING_PM1B_EVT_ADDR;
    fadt->pm1b_cnt_blk  = (u32)WORKING_PM1B_CTRL_ADDR;
    
    fadt->pm2_cnt_blk   = (u32)WORKING_PM2_CTRL_ADDR;
    fadt->pm2_cnt_len  = (u8) WORKING_PM2_CTRL_LEN;

    /* Put SCI IRQ if known (non-zero) */
    fadt->sci_int = (u8) WORKING_SCI_IRQ;

    /* SMI / ACPI ports — fill if you know them, else leave 0 */
    fadt->smi_cmd      = (u32) WORKING_SMI_CMD_PORT;
    fadt->acpi_enable  = (u8)  WORKING_ACPI_ENABLE;
    fadt->acpi_disable = (u8)  WORKING_ACPI_DISABLE;

    /* Other fields: */
    fadt->preferred_pm_profile = (u8) WORKING_PREFERRED_PM;
    fadt->iapc_boot_arch = (u16) WORKING_IAPC_BOOT_ARCH;
    fadt->flags = (u32) WORKING_FADT_FLAGS;


    /* finally compute checksum */
    header->checksum = 0;
    header->checksum = acpi_checksum((void *)fadt, header->length);
}