#!/bin/sh
# mcu_driver - release build helper
# SPDX-License-Identifier: GPL-2.0-only
set -e

KERNEL_DIR="${KERNEL_DIR:-/work/hp5000/hp5000-kernel}"
ARCH="${ARCH:-arm}"
CROSS_COMPILE="${CROSS_COMPILE:-arm-linux-gnueabihf-}"
KO=mcu_driver.ko

# Mirrors the in-tree kernel behaviour: strip debug information from the
# module that is installed/shipped. Set to 0 to keep everything for debug.
export INSTALL_MOD_STRIP="${INSTALL_MOD_STRIP:-1}"

make -C "$KERNEL_DIR" M="$(pwd)" ARCH="$ARCH" CROSS_COMPILE="$CROSS_COMPILE" modules

# Optional aggressive symbol strip (removes local symbol names from .symtab).
# Validate on target before shipping: STRIP_UNNEEDED=1 ./build.sh
if [ "${STRIP_UNNEEDED:-0}" = "1" ] && [ -f "$KO" ]; then
    "${CROSS_COMPILE}strip" --strip-unneeded "$KO"
fi

if [ -f "$KO" ]; then
    {
        echo "module      : $KO"
        echo "sha256      : $(sha256sum "$KO" | awk '{print $1}')"
        echo "size        : $(stat -c %s "$KO") bytes"
        echo "version     : $(modinfo -F version "$KO" 2>/dev/null)"
        echo "license     : $(modinfo -F license "$KO" 2>/dev/null)"
        echo "srcversion  : $(modinfo -F srcversion "$KO" 2>/dev/null)"
        echo "vermagic    : $(modinfo -F vermagic "$KO" 2>/dev/null)"
        echo "compiler    : $("${CROSS_COMPILE}gcc" --version 2>/dev/null | head -1)"
        echo "kernel_dir  : $KERNEL_DIR"
        echo "kernel_rel  : $(make -s -C "$KERNEL_DIR" kernelrelease 2>/dev/null)"
        echo "build_time  : $(date -u +%Y-%m-%dT%H:%M:%SZ)"
    } > build-info.txt
    echo "== build-info.txt =="
    cat build-info.txt
fi
