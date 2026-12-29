# Build and local staging

> **Note:** This guide is adapted from Emaldo's original `BUILD.md` for this
> unpacked repository. The original archive-based `BUILD.md` is preserved verbatim
> at [`docs/original-package/BUILD.md`](docs/original-package/BUILD.md).
> Instead of extracting `sources/*.tar.gz` into `work/`, the four source trees are
> already unpacked side by side in [`sources/`](sources/).

Build on a **case-sensitive Linux filesystem**. Clone this repository to a path
whose full path (including all parent directories) contains **no spaces or colons**.

Open a Bash session in the repository root and run the commands in order in the
same session. No device connection or root privileges are needed.

## 1. Prepare the build environment

The reference build used Ubuntu 20.04 on x86-64 with the Linaro ARM hard-float cross
compiler (GCC 6.5.0, 2018.12). Host tools include GNU make, GCC, G++, flex, bison,
bc, Perl, Python 3, OpenSSL and ELF development headers, kmod, lzop, GNU coreutils,
tar, gzip and cmp.

Adjust the toolchain path below to match your installation. Check the compiler
version before continuing.

```bash
set -eu
export PATH="/usr/local/arm/gcc-linaro-6.5.0-2018.12-x86_64_arm-linux-gnueabihf/bin:$PATH"
export CROSS_COMPILE=arm-linux-gnueabihf-
export ARCH=arm LOCALVERSION=""
"${CROSS_COMPILE}gcc" --version
```

## 2. Enter the unpacked sources (SDMA firmware is already in place)

The sources are already unpacked in `sources/`, preserving hidden files
(`.config`, `.scmversion`) and symbolic links. Move into `sources/` so that relative
paths between the four source trees match Emaldo's build guide:

```bash
cd sources
export KERNEL_DIR="$PWD/linux-5.4.70-hp5000-1.0.3"
```

`lib/firmware/imx/sdma/sdma-imx6q.bin` is **already included** in the kernel tree:
it is NXP's unmodified v3.3 image from the `linux-firmware` repository, redistributed
under `LICENSE.sdma-firmware` (see `README.md` and the `LICENSE.sdma-firmware` file
next to it). So the kernel builds out of the box with no download needed.

The image differs by **one byte** (`0x1C7`: `0x7d` vs `0x7c`) from Emaldo's original
`firmware-imx-7.8` variant. For normal builds on NXP hardware the included image
works directly. If you specifically need to reproduce Emaldo's reference kernel
**byte for byte** locally, run this from the repository root *before* the kernel
build below (and restore afterwards with `git checkout -- <path>`):

```bash
# From repository root, before running section 3:
./scripts/make-emaldo-sdma.sh --in-place
# (after building, restore the tracked file with:)
# git checkout -- sources/linux-5.4.70-hp5000-1.0.3/lib/firmware/imx/sdma/sdma-imx6q.bin
```

Keep any locally patched firmware file local (for use with an NXP chipset) — do not
commit or redistribute it standalone.

`test -s "$KERNEL_DIR/lib/firmware/imx/sdma/sdma-imx6q.bin"` can be used to confirm
the file is present.

## 3. Kernel, device tree and in-tree modules

```bash
cmp "$KERNEL_DIR/.config" "$KERNEL_DIR/hp5000_config"
make -C "$KERNEL_DIR" ARCH=arm CROSS_COMPILE="$CROSS_COMPILE" LOCALVERSION="" -j8 all
test -s "$KERNEL_DIR/Module.symvers"
test -s "$KERNEL_DIR/arch/arm/boot/zImage"
test -s "$KERNEL_DIR/arch/arm/boot/dts/hp5000.dtb"
test -s "$KERNEL_DIR/drivers/bluetooth/rtk_btusb.ko"
```

Keep the generated headers and `Module.symvers` for the external modules.
This configuration enables `CONFIG_MODVERSIONS`, so `modules_prepare`
alone is insufficient. See `HP5000-BUILD.md` in the Linux source tree for
kernel build options and instructions for staging in-tree modules.

## 4. U-Boot

Keep the supplied `.config` and `.scmversion`. See `HP5000-BUILD.md` in the
U-Boot source tree. Skip the board maintenance section when building.
The eMMC write and erase examples can destroy device data.

```bash
(
    cd u-boot-2021.04-hp5000-1.0.3
    bash -e ./build.sh
    test -s u-boot.imx
)
```

## 5. MCU Linux driver

`KERNEL_DIR` is exported from step 2; pass it explicitly here so the module always
builds against this kernel tree:

```bash
(
    cd mcu_driver-1.0.5/my_uart
    KERNEL_DIR="$KERNEL_DIR" sh ./build.sh
    test -s mcu_driver.ko
    test -s build-info.txt
)
```

The build produces `mcu_driver.ko` and a local `build-info.txt` in
`my_uart/`. The build report includes the absolute path to your kernel
tree. Review this path before sharing the report.

## 6. AIC USB drivers

Use the separate AIC source tree for the versions in
[Components and notices](COMPONENTS.md). Run its checksum check before
building. The staging script requires a new destination directory.

```bash
(
    cd hp5000-aic-6.5.1-2.1-2.2.0-src
    sha256sum -c SHA256SUMS
    KERNEL_DIR="$KERNEL_DIR" sh ./build.sh
    DESTDIR="$PWD/stage" sh ./stage.sh
    for module in aic8800_fdrv aic_load_fw aic_btusb; do
        test -s "stage/lib/modules/5.4.70/$module.ko"
    done
)
```

Only the three AIC modules are staged by these commands. Keep them
separate from earlier AIC modules built from the kernel tree. The
commands build and stage files locally without installing modules on
the host or writing to a device.

Note: the AIC drivers load device firmware from `/lib/firmware/aic8800D80` at runtime.
These runtime firmware files are not in Emaldo's source tarballs, but this repository
includes them in [`firmware/aic8800D80/`](firmware/aic8800D80/) under `LICENSE.aic`
(redistributed unchanged with AIC Semiconductor's written permission for those exact
SHA-256 hashes — see `docs/WIRELESS_FIRMWARE.md`). Copy them (and `LICENSE.aic`) to
`/lib/firmware/aic8800D80/` on your target rootfs, along with `wireless-regdb`, to use
Wi-Fi/Bluetooth on a device.
