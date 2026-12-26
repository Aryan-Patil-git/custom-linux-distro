#include "partitioner.h"

#include <stdio.h>
#include <string.h>

static void put_le16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static void put_le32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

int partitioner_plan_default(const char *device_path, uint32_t total_sectors,
                             uint32_t swap_mib, DiskPlan *out_plan) {
    if (!device_path || !out_plan || total_sectors <= ALIGNMENT_SECTORS * 4u) {
        return -1;
    }
    memset(out_plan, 0, sizeof(*out_plan));
    snprintf(out_plan->device_path, sizeof(out_plan->device_path), "%s", device_path);
    out_plan->total_sectors = total_sectors;

    uint32_t swap_sectors = swap_mib * 2048u; /* 1 MiB = 2048 * 512B sectors */
    if (swap_sectors > 0 && ALIGNMENT_SECTORS + swap_sectors + ALIGNMENT_SECTORS >= total_sectors) {
        return -1;
    }

    uint32_t cursor = ALIGNMENT_SECTORS;
    size_t idx = 0;

    if (swap_sectors > 0) {
        PartitionSpec *swap = &out_plan->entries[idx++];
        swap->bootable = 0x00u;
        swap->part_type = PART_TYPE_LINUX_SWAP;
        swap->start_lba = cursor;
        swap->sector_count = swap_sectors;
        snprintf(swap->label, sizeof(swap->label), "swap");
        cursor += swap_sectors;
    }

    PartitionSpec *root = &out_plan->entries[idx++];
    root->bootable = 0x80u;
    root->part_type = PART_TYPE_LINUX_NATIVE;
    root->start_lba = cursor;
    root->sector_count = total_sectors - cursor;
    snprintf(root->label, sizeof(root->label), "root");

    out_plan->count = idx;
    return 0;
}

bool partitioner_validate_plan(const DiskPlan *plan, char *err_buf, size_t err_len) {
    if (!plan || plan->count == 0 || plan->count > 4) {
        if (err_buf) snprintf(err_buf, err_len, "Invalid partition count");
        return false;
    }
    int bootable_count = 0;
    for (size_t i = 0; i < plan->count; ++i) {
        const PartitionSpec *p = &plan->entries[i];
        if (p->start_lba < ALIGNMENT_SECTORS || p->sector_count == 0) {
            if (err_buf) snprintf(err_buf, err_len, "Partition %u has invalid bounds", (unsigned)(i + 1));
            return false;
        }
        uint64_t end_i = (uint64_t)p->start_lba + (uint64_t)p->sector_count;
        if (end_i > (uint64_t)plan->total_sectors) {
            if (err_buf) snprintf(err_buf, err_len, "Partition %u exceeds disk sectors", (unsigned)(i + 1));
            return false;
        }
        if (p->bootable == 0x80u) {
            bootable_count++;
        }
        for (size_t j = i + 1; j < plan->count; ++j) {
            const PartitionSpec *q = &plan->entries[j];
            uint64_t end_j = (uint64_t)q->start_lba + (uint64_t)q->sector_count;
            if ((uint64_t)p->start_lba < end_j && (uint64_t)q->start_lba < end_i) {
                if (err_buf) snprintf(err_buf, err_len, "Partitions %u and %u overlap",
                                      (unsigned)(i + 1), (unsigned)(j + 1));
                return false;
            }
        }
    }
    if (bootable_count != 1) {
        if (err_buf) snprintf(err_buf, err_len, "Expected exactly 1 bootable partition (got %d)", bootable_count);
        return false;
    }
    return true;
}

int partitioner_format_sfdisk_script(const DiskPlan *plan, char *out_buf, size_t out_len) {
    if (!plan || !out_buf || out_len == 0) {
        return -1;
    }
    int n = snprintf(out_buf, out_len, "label: dos\nunit: sectors\n\n");
    if (n < 0 || (size_t)n >= out_len) {
        return -1;
    }
    size_t pos = (size_t)n;
    for (size_t i = 0; i < plan->count; ++i) {
        const PartitionSpec *p = &plan->entries[i];
        int w = snprintf(out_buf + pos, out_len - pos,
                         "%s%u : start=%u, size=%u, type=%02x%s\n",
                         plan->device_path, (unsigned)(i + 1),
                         p->start_lba, p->sector_count, p->part_type,
                         p->bootable == 0x80u ? ", bootable" : "");
        if (w < 0 || pos + (size_t)w >= out_len) {
            return -1;
        }
        pos += (size_t)w;
    }
    return 0;
}

int partitioner_write_mbr_image(const char *image_path, const DiskPlan *plan) {
    char err[128];
    if (!image_path || !partitioner_validate_plan(plan, err, sizeof(err))) {
        return -1;
    }
    uint8_t mbr[SECTOR_SIZE];
    memset(mbr, 0, sizeof(mbr));

    for (size_t i = 0; i < plan->count; ++i) {
        const PartitionSpec *p = &plan->entries[i];
        uint8_t *slot = mbr + 446u + i * 16u;
        slot[0] = p->bootable;
        slot[1] = 0xFEu;
        slot[2] = 0xFFu;
        slot[3] = 0xFFu;
        slot[4] = p->part_type;
        slot[5] = 0xFEu;
        slot[6] = 0xFFu;
        slot[7] = 0xFFu;
        put_le32(slot + 8, p->start_lba);
        put_le32(slot + 12, p->sector_count);
    }
    put_le16(mbr + 510u, 0xAA55u);

    FILE *fp = fopen(image_path, "r+b");
    if (!fp) {
        fp = fopen(image_path, "wb");
    }
    if (!fp) {
        return -1;
    }
    if (fseek(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return -1;
    }
    size_t written = fwrite(mbr, 1, sizeof(mbr), fp);
    fclose(fp);
    return (written == sizeof(mbr)) ? 0 : -1;
}
