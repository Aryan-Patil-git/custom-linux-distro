#ifndef DISTRO_FORMATTER_H
#define DISTRO_FORMATTER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define EXT_SUPERBLOCK_OFFSET   1024u
#define EXT_MAGIC_REL_OFFSET    56u
#define EXT_SUPER_MAGIC         0xEF53u

#define SWAP_PAGE_SIZE          4096u
#define SWAP_SIGNATURE_OFFSET   (SWAP_PAGE_SIZE - 10u)
#define SWAP_SIGNATURE_STR      "SWAPSPACE2"

typedef struct {
    uint8_t  bootable;
    uint8_t  part_type;
    uint32_t start_lba;
    uint32_t sector_count;
} VerifiedPartition;

typedef struct {
    bool              valid_mbr;
    size_t            partition_count;
    VerifiedPartition partitions[4];
    int               swap_index;
    int               root_index;
} PartitionVerification;

typedef enum {
    FS_UNKNOWN = 0,
    FS_EXT_FAMILY = 1,
    FS_LINUX_SWAP = 2
} DetectedFs;

int        formatter_verify_mbr(const char *image_path, PartitionVerification *out);
int        formatter_write_test_superblock(const char *image_path, uint32_t part_start_lba,
                                           uint8_t part_type, const char *volume_label);
DetectedFs formatter_detect_partition_fs(const char *image_path, uint32_t part_start_lba);
int        formatter_build_mkfs_command(const char *device_path, uint8_t part_type,
                                        const char *label, char *out_cmd, size_t out_len);

#endif /* DISTRO_FORMATTER_H */
