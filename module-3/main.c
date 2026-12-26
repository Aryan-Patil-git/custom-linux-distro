#include "formatter.h"

#include <stdio.h>

static const char *fs_name(DetectedFs fs) {
    switch (fs) {
        case FS_EXT_FAMILY: return "ext2/ext3/ext4";
        case FS_LINUX_SWAP: return "Linux swap";
        default:            return "unformatted/unknown";
    }
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <disk_image>\n", argv[0]);
        return 1;
    }
    PartitionVerification pv;
    if (formatter_verify_mbr(argv[1], &pv) != 0) {
        fprintf(stderr, "Error: could not read MBR from '%s'\n", argv[1]);
        return 1;
    }
    if (!pv.valid_mbr) {
        fprintf(stderr, "Error: invalid MBR signature in '%s'\n", argv[1]);
        return 2;
    }
    printf("Verified MBR in %s (%lu partitions)\n", argv[1], (unsigned long)pv.partition_count);
    for (size_t i = 0; i < pv.partition_count; ++i) {
        const VerifiedPartition *p = &pv.partitions[i];
        DetectedFs fs = formatter_detect_partition_fs(argv[1], p->start_lba);
        char cmd[256];
        formatter_build_mkfs_command(argv[1], p->part_type,
                                     p->part_type == 0x82u ? "SWAP" : "ROOT", cmd, sizeof(cmd));
        printf("  Part #%lu: type=0x%02x start=%u sectors=%u fs=%s\n    format cmd: %s\n",
               (unsigned long)(i + 1), p->part_type, p->start_lba, p->sector_count,
               fs_name(fs), cmd);
    }
    return 0;
}
