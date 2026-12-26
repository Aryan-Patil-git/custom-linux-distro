# Custom Linux Distribution From Scratch (`custom-linux-distro`)

[![CI](https://github.com/Aryan-Patil-git/custom-linux-distro/actions/workflows/ci.yml/badge.svg)](https://github.com/Aryan-Patil-git/custom-linux-distro/actions/workflows/ci.yml)

Unified 4-module systems project inspired by **dr Jonas Birch's "Build Your Own Linux Distribution"** series:
1. **Module 1 (`ERXQ7SQOoh8`)**: Minimal BusyBox-based USB installer distro (`initramfs`, `/init`, `/etc/fstab`, build script).
2. **Module 2 (`pQwh808TbKY`)**: Disk Partitioner (`partitioner.c`) — calculates 1 MiB-aligned swap (`0x82`) + bootable Linux root (`0x83`) MBR layouts, emits `sfdisk` scripts, and writes MBR partition tables.
3. **Module 3 (`LYgn9lFtRE8`)**: Disk Formatter & Partition Verifier (`formatter.c`) — verifies MBR signatures/partitions, detects real `ext2/ext3/ext4` superblock magic (`0xEF53`) and Linux swap v2 signatures (`SWAPSPACE2`), and generates `mkfs.ext4`/`mkswap` commands.
4. **Module 4 (`ss2EQFF50d8`)**: Phase 1 & Phase 2 Installation Program (`installer.c`, `phase2_setup.sh`) — orchestrates partitioning, verification, formatting, base package staging, bootloader config, and Phase 2 post-reboot setup.

## Repository Structure

```text
custom-linux-distro/
├── module-1/           # Minimal BusyBox USB distro & initramfs builder
├── module-2/           # MBR disk partitioner & sfdisk planner (C)
├── module-3/           # Partition verifier & disk formatter (C)
├── module-4/           # Phase 1 installer (C) & Phase 2 setup script
├── integration/        # End-to-end integration test across Modules 2 -> 3 -> 4
├── Dockerfile
├── docker-compose.yml
└── Makefile
```

## Quickstart

### Native Host Build & Integration Test (Windows / Linux / macOS)

```bash
gcc -std=c11 -Wall -Wextra -Werror -O2 -o build/test_pipeline module-2/partitioner.c module-3/formatter.c module-4/installer.c integration/test_pipeline.c
./build/test_pipeline
```

### Full Linux USB Initramfs Build via Docker

```bash
docker compose up --build
```

## Architecture Pipeline

```mermaid
flowchart LR
    M1["Module 1\nBusyBox USB initramfs\n(/init, /etc/fstab)"] --> M2["Module 2\nMBR Disk Partitioner\n(1 MiB-aligned swap + root)"]
    M2 --> M3["Module 3\nPartition Verifier &\nFormatter (ext4 / swap)"]
    M3 --> M4["Module 4\nPhase 1 & Phase 2\nSystem Installer"]
```

## Reproducible Verification Output

Reproduce locally:
```bash
make all && make test
```

Observed output:
```text
Running custom-linux-distro integration pipeline tests...
  [PASS] test_end_to_end_pipeline (Module 2 -> Module 3 -> Module 4)
All custom-linux-distro integration tests passed!
```

## Known Limitations & Future Improvements

- **Legacy MBR layout:** Partitioning targets classic MBR (`0x82` swap + `0x83` Linux root) rather than GPT/UEFI boot layouts.
- **Host vs. target tooling:** Full BusyBox initramfs generation and real `mkfs.ext4`/`sfdisk` execution require Linux (or the provided Docker setup); host C tests validate the pipeline against loopback disk images.
- **Future work:** Add GPT/EFI System Partition (ESP) support, automated QEMU boot smoke tests in CI, and package signature verification.
