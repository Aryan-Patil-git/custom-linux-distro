FROM ubuntu:24.04

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    busybox-static \
    cpio \
    gzip \
    fdisk \
    e2fsprogs \
    dosfstools \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /workspace
COPY . .

RUN make test && bash module-1/build_usb_distro.sh
