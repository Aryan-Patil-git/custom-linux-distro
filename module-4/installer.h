#ifndef DISTRO_INSTALLER_H
#define DISTRO_INSTALLER_H

#include "../module-2/partitioner.h"
#include "../module-3/formatter.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    char     target_disk[128];
    uint32_t total_sectors;
    uint32_t swap_mib;
    char     hostname[64];
    char     mount_point[128];
    bool     dry_run;
} InstallConfig;

typedef struct {
    bool     partitioned;
    bool     verified;
    bool     formatted;
    bool     packages_staged;
    bool     bootloader_configured;
    DiskPlan plan;
    char     summary[512];
} InstallResult;

int installer_run_phase1(const InstallConfig *cfg, InstallResult *out_res);

#endif /* DISTRO_INSTALLER_H */
