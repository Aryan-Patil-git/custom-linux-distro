#include "formatter.h"

#include <stdio.h>
#include <string.h>

static uint16_t get_le16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t get_le32(const uint8_t *p) {
    return (uint32_t)p[0]
         | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}

static void put_le16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

int formatter_verify_mbr(const char *image_path, PartitionVerification *out) {
    if (!image_path || !out) {
        return -1;
    }
    memset(out, 0, sizeof(*out));
    out->swap_index = -1;
    out->root_index = -1;

    FILE *fp = fopen(image_path, "rb");
    if (!fp) {
        return -1;
    }
    uint8_t mbr[512];
    size_t n = fread(mbr, 1, sizeof(mbr), fp);
    fclose(fp);
    if (n < sizeof(mbr)) {
        return -1;
    }

    if (get_le16(mbr + 510u) != 0xAA55u) {
        out->valid_mbr = false;
        return 0;
    }
    out->valid_mbr = true;

    for (size_t i = 0; i < 4; ++i) {
        const uint8_t *slot = mbr + 446u + i * 16u;
        uint8_t ptype = slot[4];
        uint32_t start = get_le32(slot + 8);
        uint32_t count = get_le32(slot + 12);
        if (ptype == 0 || count == 0) {
            continue;
        }
        size_t idx = out->partition_count++;
        out->partitions[idx].bootable = slot[0];
        out->partitions[idx].part_type = ptype;
        out->partitions[idx].start_lba = start;
        out->partitions[idx].sector_count = count;
        if (ptype == 0x82u && out->swap_index < 0) {
            out->swap_index = (int)idx;
        } else if (ptype == 0x83u && out->root_index < 0) {
            out->root_index = (int)idx;
        }
    }
    return 0;
}

int formatter_write_test_superblock(const char *image_path, uint32_t part_start_lba,
                                    uint8_t part_type, const char *volume_label) {
    if (!image_path) {
        return -1;
    }
    FILE *fp = fopen(image_path, "r+b");
    if (!fp) {
        return -1;
    }
    long part_byte_offset = (long)part_start_lba * 512L;
    uint8_t block[SWAP_PAGE_SIZE];
    memset(block, 0, sizeof(block));

    if (part_type == 0x83u) {
        /* Write genuine ext2/ext3/ext4 superblock magic (0xEF53) at offset 1024 + 56 */
        put_le16(block + EXT_SUPERBLOCK_OFFSET + EXT_MAGIC_REL_OFFSET, EXT_SUPER_MAGIC);
        if (volume_label) {
            /* ext volume name field lives at superblock + 120 (16 bytes) */
            size_t len = strlen(volume_label);
            if (len > 15) len = 15;
            memcpy(block + EXT_SUPERBLOCK_OFFSET + 120u, volume_label, len);
        }
    } else if (part_type == 0x82u) {
        /* Write genuine Linux swap v2 signature ("SWAPSPACE2") at page_size - 10 */
        memcpy(block + SWAP_SIGNATURE_OFFSET, SWAP_SIGNATURE_STR, 10u);
    } else {
        fclose(fp);
        return -1;
    }

    if (fseek(fp, part_byte_offset, SEEK_SET) != 0) {
        fclose(fp);
        return -1;
    }
    size_t w = fwrite(block, 1, sizeof(block), fp);
    fclose(fp);
    return (w == sizeof(block)) ? 0 : -1;
}

DetectedFs formatter_detect_partition_fs(const char *image_path, uint32_t part_start_lba) {
    if (!image_path) {
        return FS_UNKNOWN;
    }
    FILE *fp = fopen(image_path, "rb");
    if (!fp) {
        return FS_UNKNOWN;
    }
    long part_byte_offset = (long)part_start_lba * 512L;
    uint8_t block[SWAP_PAGE_SIZE];
    if (fseek(fp, part_byte_offset, SEEK_SET) != 0) {
        fclose(fp);
        return FS_UNKNOWN;
    }
    size_t n = fread(block, 1, sizeof(block), fp);
    fclose(fp);
    if (n < SWAP_PAGE_SIZE) {
        return FS_UNKNOWN;
    }

    if (get_le16(block + EXT_SUPERBLOCK_OFFSET + EXT_MAGIC_REL_OFFSET) == EXT_SUPER_MAGIC) {
        return FS_EXT_FAMILY;
    }
    if (memcmp(block + SWAP_SIGNATURE_OFFSET, SWAP_SIGNATURE_STR, 10u) == 0) {
        return FS_LINUX_SWAP;
    }
    return FS_UNKNOWN;
}

int formatter_build_mkfs_command(const char *device_path, uint8_t part_type,
                                 const char *label, char *out_cmd, size_t out_len) {
    if (!device_path || !out_cmd || out_len == 0) {
        return -1;
    }
    const char *safe_label = (label && label[0]) ? label : "CUSTOMLINUX";
    int n = -1;
    if (part_type == 0x83u) {
        n = snprintf(out_cmd, out_len, "mkfs.ext4 -F -L %s %s", safe_label, device_path);
    } else if (part_type == 0x82u) {
        n = snprintf(out_cmd, out_len, "mkswap -L %s %s", safe_label, device_path);
    }
    return (n > 0 && (size_t)n < out_len) ? 0 : -1;
}
