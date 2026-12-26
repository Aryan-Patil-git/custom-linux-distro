#include "installer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
    InstallConfig cfg;
    memset(&cfg, 0, sizeof(cfg));
    snprintf(cfg.target_disk, sizeof(cfg.target_disk), "%s", argc >= 2 ? argv[1] : "/dev/sda");
    cfg.total_sectors = (argc >= 3) ? (uint32_t)strtoul(argv[2], NULL, 0) : 2097152u; /* 1 GiB */
    cfg.swap_mib      = (argc >= 4) ? (uint32_t)strtoul(argv[3], NULL, 0) : 128u;
    snprintf(cfg.hostname, sizeof(cfg.hostname), "%s", argc >= 5 ? argv[4] : "custom-linux");
    snprintf(cfg.mount_point, sizeof(cfg.mount_point), "/mnt/target");
    cfg.dry_run = true;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--apply") == 0) {
            cfg.dry_run = false;
        }
    }

    InstallResult res;
    if (installer_run_phase1(&cfg, &res) != 0) {
        fprintf(stderr, "Phase 1 installer failed: %s\n", res.summary);
        return 1;
    }
    printf("%s\n", res.summary);
    return 0;
}
