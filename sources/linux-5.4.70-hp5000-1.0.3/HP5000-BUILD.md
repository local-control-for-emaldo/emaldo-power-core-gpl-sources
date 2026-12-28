# HP5000 Linux 5.4.70 — kernel release 1.0.3

This archive contains Linux sources for the HP5000 board (NXP i.MX6ULL)
from revision `df380902641eacce2d61c2a92e153c8bb1ce8ae1`. It includes
this guide and an exact copy of `hp5000_config` named `.config`. See
`COPYING`, `LICENSES/` and the notices in the individual files.

## Build

Extract the archive with tar on a case-sensitive Linux filesystem. Use a
fresh directory with no spaces in its full path. Run the commands below
from the extracted kernel root in one shell.

The reference build used the Linaro ARM hard-float toolchain (GCC 6.5.0,
2018.12). Host tools include GNU make, GCC/G++, flex, bison, bc, Perl,
Python 3, libssl-dev, libelf-dev, kmod, lzop and cmp.

Adjust the compiler path to match your installation.

```sh
set -eu
export PATH="/usr/local/arm/gcc-linaro-6.5.0-2018.12-x86_64_arm-linux-gnueabihf/bin:$PATH"
export ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf- LOCALVERSION=""
"${CROSS_COMPILE}gcc" --version
cmp hp5000_config .config
test -s lib/firmware/imx/sdma/sdma-imx6q.bin
```

The supplied configuration embeds the SDMA firmware file checked above
in the kernel image. For a standard build, run the following command.
For a build with specified metadata, use the alternative below instead.

```sh
make -j8 all
```

The original `build.sh` is optional. It copies `zImage` to the source
root, copies `hp5000.dtb` there as `imx6ul-14x14-evk.dtb`, and overwrites
`hp5000_config` with the current `.config`. Use a separate working copy
if you run that script.

## Optional build metadata

By default, the kernel build records the local user and host names.
The GPU driver also uses the make variable `HOST`. To use generic labels,
start from a fresh extraction, run the setup commands above and replace
the standard build command with the following.

```sh
export KBUILD_BUILD_USER=builder KBUILD_BUILD_HOST=buildhost
make -j8 HOST="$KBUILD_BUILD_HOST" all
```

Generic labels change the resulting image. For a comparison with a
specific build, use its original user, host, build number
(`KBUILD_BUILD_VERSION`) and timestamp (`KBUILD_BUILD_TIMESTAMP`).
If the initial RAM filesystem was built at a different time, build
`usr/initramfs_data.o` first with its own `KBUILD_BUILD_TIMESTAMP`,
then run the full build with the kernel timestamp. Compare the
uncompressed `arch/arm/boot/Image` separately. The lzop version and
compression timestamp can affect `zImage`.

## Check the build outputs

```sh
test -s arch/arm/boot/Image
test -s arch/arm/boot/zImage
test -s arch/arm/boot/dts/hp5000.dtb
test -s drivers/bluetooth/rtk_btusb.ko
test -s Module.symvers
```

The board device tree source is `arch/arm/boot/dts/hp5000.dts`.
`CONFIG_BT_RTKBTUSB=m` builds the Realtek Bluetooth module from
`rtk_bt`, `rtk_misc` and `rtk_coex`. Keep the generated headers and
`Module.symvers` for external modules because `CONFIG_MODVERSIONS` is
enabled. Use the separate archives for the MCU driver and the newer AIC
drivers.

## Optional local staging of in-tree modules

Run these commands from the same kernel root after a successful build.
They create a fresh staging directory and print its path. Keep
`INSTALL_MOD_PATH` set for this step to avoid installing into the host
filesystem.

```sh
stage=$(mktemp -d "$PWD/staged-root.XXXXXXXX")
make INSTALL_MOD_PATH="$stage" modules_install
test -s "$stage/lib/modules/5.4.70/kernel/drivers/bluetooth/rtk_btusb.ko"
printf 'Staged modules in %s\n' "$stage"
```

The `build` and `source` symbolic links under `lib/modules/5.4.70/`
can point to absolute paths on the build host. Review their targets
before sharing the staged files.
