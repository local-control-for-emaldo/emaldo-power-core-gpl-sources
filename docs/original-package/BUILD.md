# Build and local staging

Extract the ZIP on a case-sensitive Linux filesystem. Before building,
rename the extracted folder from `Emaldo Power Core source` to
`Emaldo-Power-Core-source`. The full path, including all parent
directories, must contain no spaces or colons.

Open a Bash session in the renamed folder containing this guide.
Run the commands in order in the same session. No device connection
or root privileges are needed.

## 1. Prepare the build environment

The reference build used Ubuntu 20.04 on x86-64 with the Linaro ARM
hard-float cross compiler (GCC 6.5.0, 2018.12). Host tools include
GNU make, GCC, G++, flex, bison, bc, Perl, Python 3, OpenSSL and ELF
development headers, kmod, lzop, GNU coreutils, tar, gzip and cmp.

Adjust the toolchain path below to match your installation. Check the
compiler version before continuing.

```bash
set -eu
export PATH="/usr/local/arm/gcc-linaro-6.5.0-2018.12-x86_64_arm-linux-gnueabihf/bin:$PATH"
export CROSS_COMPILE=arm-linux-gnueabihf-
export ARCH=arm LOCALVERSION=""
"${CROSS_COMPILE}gcc" --version
```

## 2. Verify and extract

Start with a new workspace. The following commands create `work/` and
preserve the hidden files and symbolic links in the source archives.

```bash
sha256sum -c SHA256SUMS
mkdir work
for archive in sources/*.tar.gz; do
    tar -xzf "$archive" -C work
done
cd work
export KERNEL_DIR="$PWD/linux-5.4.70-hp5000-1.0.3"
```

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
alone is insufficient. See `HP5000-BUILD.md` in the Linux archive for
kernel build options and instructions for staging in-tree modules.

## 4. U-Boot

Keep the supplied `.config` and `.scmversion`. See `HP5000-BUILD.md` in the
U-Boot archive. Skip the board maintenance section when building.
The eMMC write and erase examples can destroy device data.

```bash
(
    cd u-boot-2021.04-hp5000-1.0.3
    bash -e ./build.sh
    test -s u-boot.imx
)
```

## 5. MCU Linux driver

```bash
(
    cd mcu_driver-1.0.5/my_uart
    sh ./build.sh
    test -s mcu_driver.ko
    test -s build-info.txt
)
```

The build produces `mcu_driver.ko` and a local `build-info.txt` in
`my_uart/`. The build report includes the absolute path to your kernel
tree. Review this path before sharing the report.

## 6. AIC USB drivers

Use the separate AIC archive for the versions in
[Components and notices](COMPONENTS.md). Run its checksum check before
building. The staging script requires a new destination directory.

```bash
(
    cd hp5000-aic-6.5.1-2.1-2.2.0-src
    sha256sum -c SHA256SUMS
    sh ./build.sh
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
