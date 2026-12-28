# Emaldo Power Core source

This package contains four source archives for the HP5000 board.
The table below lists the included versions and shows where to find
the source code for each component.

| Component | Included version | Source |
|---|---|---|
| Linux kernel and device tree | Linux 5.4.70, HP5000 kernel release 1.0.3 | [Kernel](sources/linux-5.4.70-hp5000-1.0.3.tar.gz) |
| Realtek USB Bluetooth | 3.1.523c92e.20210706-141239 | Included in the kernel archive |
| U-Boot | U-Boot 2021.04, HP5000 bootloader release 1.0.3 | [Bootloader](sources/u-boot-2021.04-hp5000-1.0.3.tar.gz) |
| MCU Linux driver | 1.0.5 | [MCU driver](sources/mcu_driver-1.0.5-src.tar.gz) |
| AIC Wi-Fi / firmware loader / Bluetooth | 6.5.1 / 2.1 / 2.2.0 | [AIC drivers](sources/hp5000-aic-6.5.1-2.1-2.2.0-src.tar.gz) |

## Getting started

1. Extract the ZIP to a new directory on Linux. Run `sha256sum -c SHA256SUMS`
   from the directory containing this file.
2. Read [Components and notices](COMPONENTS.md) for source revisions,
   changes and licensing information.
3. Follow [Build and local staging](BUILD.md). Preserve hidden files and
   symbolic links when extracting the source archives.
