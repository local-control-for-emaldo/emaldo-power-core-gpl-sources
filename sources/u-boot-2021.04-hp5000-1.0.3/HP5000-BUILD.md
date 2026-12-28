# HP5000 U-Boot 2021.04 — bootloader release 1.0.3

This archive contains the HP5000 bootloader sources from revision
`99885ff336fc3069e5e98e0d0b95a09da77787ba`. The archive adds this guide
and `.scmversion` to the source tree. The translated board maintenance
notes appear at the end of this guide. See `Licenses/README` and the notices
in the individual files.

## Board configuration

The supplied `.config` selects the U-Boot build target
`CONFIG_TARGET_MX6ULL_14X14_EVK` for the HP5000 board (i.MX6ULL, eMMC).
The device tree source is `arch/arm/dts/imx6ull-14x14-evk-emmc.dts`.
The board header `include/configs/mx6ullevk.h` defines the HP5000
bootloader release as `1.0.3`.

Keep both `.config` and `.scmversion` when extracting the archive.
The latter preserves the `-g99885ff3` suffix without Git history.
If you modify the sources for a different release, update or remove
`.scmversion` to avoid identifying that build as the original revision.

## Build

No device connection is required. **Skip the eMMC write and erase
examples at the end of this guide when building or checking the
image.** Running those commands can destroy data or prevent the device
from booting.

Extract the archive with tar into a fresh directory on a case-sensitive
Linux filesystem. Use a full path without spaces. Run the commands from
the extracted U-Boot root. Keep the supplied configuration. Running
`make mrproper` removes `.config`, and a generic defconfig can replace
the board settings.

The reference build used the Linaro ARM hard-float toolchain (GCC 6.5.0,
2018.12). Host tools include Bash, GNU make, a C compiler, flex, bison,
OpenSSL development headers, Python 3 and GNU grep. Adjust the toolchain
path below to match your installation.

```bash
set -eu
export PATH="/usr/local/arm/gcc-linaro-6.5.0-2018.12-x86_64_arm-linux-gnueabihf/bin:$PATH"
arm-linux-gnueabihf-gcc --version
test -s .config
test -s .scmversion
bash -e ./build.sh
```

The script runs make with `ARCH=arm` and
`CROSS_COMPILE=arm-linux-gnueabihf-`, then renames `u-boot-dtb.imx`
to `u-boot.imx` in the source root.

## Check the image

For the unmodified archive, run these checks in the same shell.

```bash
test -s u-boot.imx
grep -aFq 'U-Boot 2021.04-g99885ff3' u-boot.imx
grep -aFq 'uboot_version=1.0.3 ' u-boot.imx
printf '%s\n' 'Found both expected version strings in u-boot.imx.'
```

These checks confirm that the image contains both version strings.
The build timestamp can vary. Verifying that the image boots on a device
requires separate testing.

## Board maintenance notes

Translated and moved here on 2026-12-15 for the source archive.

**Warning.** The following examples write to eMMC or erase saved
bootloader settings. Running them can destroy data or prevent the
device from booting. Skip this section when building or checking the
image. The device names and storage locations refer to the original
board setup. Confirm the hardware, storage layout and recovery procedure
with the device maintainer before any installation.

### Bootloader update from a running Linux system

The original example writes the bootloader image without erasing the
saved U-Boot environment.

```text
echo 0 > /sys/block/mmcblk1boot0/force_ro
dd if=u-boot.imx of=/dev/mmcblk1boot0 bs=1024 seek=1 conv=fsync
echo 1 > /sys/block/mmcblk1boot0/force_ro
```

### Erase the saved U-Boot environment

This is a separate, destructive operation. It is not part of the
bootloader update above.

```text
dd if=/dev/zero of=/dev/mmcblk1 bs=512 count=16 seek=1792 conv=fsync
```

### Bootloader release number

To change the release number for a different build, edit
`CONFIG_UBOOT_VERSION` in `include/configs/mx6ullevk.h`.
