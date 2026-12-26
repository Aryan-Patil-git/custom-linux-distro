#include "partitioner.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    if (argc < 4) {
        fprintf(stderr, "Usage: %s <device_or_image> <total_sectors> <swap_mib> [--write]\n", argv[0]);
        return 1;
    }
    const char *target = argv[1];
    uint32_t total_sectors = (uint32_t)strtoul(argv[2], NULL, 0);
    uint32_t swap_mib = (uint32_t)strtoul(argv[3], NULL, 0);
    bool do_write = (argc >= 5 && argv[4][0] == '-' && argv[4][1] == '-');

    DiskPlan plan;
    if (partitioner_plan_default(target, total_sectors, swap_mib, &plan) != 0) {
        fprintf(stderr, "Error: disk too small for requested swap=%u MiB\n", swap_mib);
        return 1;
    }
    char err[128];
    if (!partitioner_validate_plan(&plan, err, sizeof(err))) {
        fprintf(stderr, "Validation failed: %s\n", err);
        return 1;
    }
    char script[1024];
    partitioner_format_sfdisk_script(&plan, script, sizeof(script));
    printf("=== Generated sfdisk Partition Plan ===\n%s", script);

    if (do_write) {
        if (partitioner_write_mbr_image(target, &plan) != 0) {
            fprintf(stderr, "Error: failed to write MBR to '%s'\n", target);
            return 1;
        }
        printf("Wrote MBR partition table to %s\n", target);
    }
    return 0;
}
