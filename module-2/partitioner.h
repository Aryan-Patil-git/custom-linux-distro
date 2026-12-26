#ifndef DISTRO_PARTITIONER_H
#define DISTRO_PARTITIONER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SECTOR_SIZE            512u
#define ALIGNMENT_SECTORS      2048u /* 1 MiB alignment */
#define PART_TYPE_LINUX_SWAP   0x82u
#define PART_TYPE_LINUX_NATIVE 0x83u

typedef struct {
    uint8_t  bootable;     /* 0x80 or 0x00 */
    uint8_t  part_type;    /* 0x82 swap, 0x83 Linux */
    uint32_t start_lba;
    uint32_t sector_count;
    char     label[32];
} PartitionSpec;

typedef struct {
    char          device_path[128];
    uint32_t      total_sectors;
    size_t        count;
    PartitionSpec entries[4];
} DiskPlan;

int  partitioner_plan_default(const char *device_path, uint32_t total_sectors,
                              uint32_t swap_mib, DiskPlan *out_plan);
bool partitioner_validate_plan(const DiskPlan *plan, char *err_buf, size_t err_len);
int  partitioner_format_sfdisk_script(const DiskPlan *plan, char *out_buf, size_t out_len);
int  partitioner_write_mbr_image(const char *image_path, const DiskPlan *plan);

#endif /* DISTRO_PARTITIONER_H */
