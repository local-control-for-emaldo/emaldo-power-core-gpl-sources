#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
set -eu
cd "$(dirname "$0")"
: "${KERNEL_DIR:?Set KERNEL_DIR to the absolute path of a built ARM Linux 5.4.70 tree}"
case "$KERNEL_DIR" in /*) ;; *) echo "KERNEL_DIR must be absolute" >&2; exit 1 ;; esac
test -s "$KERNEL_DIR/Module.symvers" || { echo "Full kernel build required (Module.symvers)" >&2; exit 1; }
for path in drivers/net/wireless/aic8800 drivers/bluetooth/aic_btusb; do
    make -C "$KERNEL_DIR" ARCH=arm CROSS_COMPILE="${CROSS_COMPILE:-arm-linux-gnueabihf-}" LOCALVERSION="" M="$PWD/$path" modules
done
for file in drivers/net/wireless/aic8800/aic8800_fdrv/aic8800_fdrv.ko drivers/net/wireless/aic8800/aic_load_fw/aic_load_fw.ko drivers/bluetooth/aic_btusb/aic_btusb.ko; do
    test -s "$file"
    sha256sum "$file"
    if command -v modinfo >/dev/null 2>&1; then
        modinfo "$file" | grep -E '^(version|srcversion|vermagic|depends):'
    fi
done
