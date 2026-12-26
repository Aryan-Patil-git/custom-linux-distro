#!/usr/bin/env bash
# Module 1 (ERXQ7SQOoh8): Build minimal BusyBox-based initramfs & USB image
set -euo pipefail

BUILD_DIR="${BUILD_DIR:-build/module-1}"
ROOTFS="${BUILD_DIR}/initramfs-root"

mkdir -p "${ROOTFS}"/{bin,sbin,etc,proc,sys,dev,usr/bin,usr/sbin,mnt/target}
cp module-1/rootfs/init "${ROOTFS}/init"
chmod +x "${ROOTFS}/init"
cp module-1/rootfs/etc/fstab "${ROOTFS}/etc/fstab"

if command -v busybox >/dev/null 2>&1; then
    cp "$(command -v busybox)" "${ROOTFS}/bin/busybox"
    for applet in sh ls cat mount umount mkdir cp mv rm echo ps ip ifconfig; do
        ln -sf busybox "${ROOTFS}/bin/${applet}"
    done
else
    echo "Warning: busybox not found on host; initramfs skeleton created without static busybox binary."
fi

if [ -x build/distro-installer ]; then
    cp build/distro-installer "${ROOTFS}/usr/bin/distro-installer"
fi

(
    cd "${ROOTFS}"
    find . | cpio -H newc -o 2>/dev/null | gzip -9 > "../../initramfs.cpio.gz"
)
echo "Built ${BUILD_DIR}/../initramfs.cpio.gz"
