#include "../module-2/partitioner.h"
#include "../module-3/formatter.h"
#include "../module-4/installer.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int create_blank_disk(const char *path, size_t size_bytes) {
    FILE *fp = fopen(path, "wb");
    if (!fp) {
        return -1;
    }
    if (size_bytes > 0) {
        if (fseek(fp, (long)(size_bytes - 1u), SEEK_SET) != 0) {
            fclose(fp);
            return -1;
        }
        uint8_t zero = 0;
        if (fwrite(&zero, 1, 1, fp) != 1) {
            fclose(fp);
            return -1;
        }
    }
    fclose(fp);
    return 0;
}

static void test_end_to_end_pipeline(void) {
    const char *img = "build/test_disk.img";
    /* 16 MiB disk image = 32768 sectors */
    const uint32_t total_sectors = 32768u;
    assert(create_blank_disk(img, (size_t)total_sectors * 512u) == 0);

    /* Module 2: Plan & generate sfdisk script */
    DiskPlan plan;
    assert(partitioner_plan_default(img, total_sectors, 4u, &plan) == 0);
    assert(plan.count == 2);
    assert(plan.entries[0].part_type == PART_TYPE_LINUX_SWAP);
    assert(plan.entries[1].part_type == PART_TYPE_LINUX_NATIVE);
    assert(plan.entries[1].bootable == 0x80u);

    char sfdisk_buf[512];
    assert(partitioner_format_sfdisk_script(&plan, sfdisk_buf, sizeof(sfdisk_buf)) == 0);
    assert(strstr(sfdisk_buf, "label: dos") != NULL);
    assert(strstr(sfdisk_buf, "type=82") != NULL);
    assert(strstr(sfdisk_buf, "type=83, bootable") != NULL);

    /* Module 4: Run full Phase 1 installer pipeline (invokes Module 2 + Module 3) */
    InstallConfig cfg;
    memset(&cfg, 0, sizeof(cfg));
    snprintf(cfg.target_disk, sizeof(cfg.target_disk), "%s", img);
    cfg.total_sectors = total_sectors;
    cfg.swap_mib = 4u;
    snprintf(cfg.hostname, sizeof(cfg.hostname), "birch-linux");
    snprintf(cfg.mount_point, sizeof(cfg.mount_point), "/mnt/target");
    cfg.dry_run = false;

    InstallResult res;
    assert(installer_run_phase1(&cfg, &res) == 0);
    assert(res.partitioned && res.verified && res.formatted);
    assert(res.packages_staged && res.bootloader_configured);

    /* Module 3: Independently verify written MBR and filesystem signatures */
    PartitionVerification pv;
    assert(formatter_verify_mbr(img, &pv) == 0);
    assert(pv.valid_mbr);
    assert(pv.partition_count == 2);
    assert(pv.swap_index == 0);
    assert(pv.root_index == 1);

    assert(formatter_detect_partition_fs(img, pv.partitions[0].start_lba) == FS_LINUX_SWAP);
    assert(formatter_detect_partition_fs(img, pv.partitions[1].start_lba) == FS_EXT_FAMILY);

    char mkfs_cmd[256];
    assert(formatter_build_mkfs_command("/dev/sda2", 0x83u, "ROOT", mkfs_cmd, sizeof(mkfs_cmd)) == 0);
    assert(strcmp(mkfs_cmd, "mkfs.ext4 -F -L ROOT /dev/sda2") == 0);

    printf("  [PASS] test_end_to_end_pipeline (Module 2 -> Module 3 -> Module 4)\n");
}

int main(void) {
    printf("Running custom-linux-distro integration pipeline tests...\n");
    test_end_to_end_pipeline();
    printf("All custom-linux-distro integration tests passed!\n");
    return 0;
}
