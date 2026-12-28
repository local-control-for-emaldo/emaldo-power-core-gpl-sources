# Components and notices

The revisions below identify the source trees used to prepare these
archives. File paths are relative to the root of each extracted archive.

## Linux and Realtek Bluetooth

- Linux 5.4.70, HP5000 kernel release 1.0.3
- Source revision: `df380902641eacce2d61c2a92e153c8bb1ce8ae1`
- `HP5000-BUILD.md` replaces the brief board build notes. The archive
  includes a copy of `hp5000_config` named `.config`.
- The board device tree source is `arch/arm/boot/dts/hp5000.dts`.
  Build the device tree using the included kernel tree.
- The supplied configuration embeds `lib/firmware/imx/sdma/sdma-imx6q.bin`
  in the kernel image.
- `CONFIG_BT_RTKBTUSB=m` builds `rtk_btusb.ko` version
  `3.1.523c92e.20210706-141239`. The `rtk_bt`, `rtk_coex` and
  `rtk_misc` source and header files are in `drivers/bluetooth/`.
- See `COPYING`, `LICENSES/` and the individual file notices.

## U-Boot

- U-Boot 2021.04, HP5000 bootloader release 1.0.3
- Source revision: `99885ff336fc3069e5e98e0d0b95a09da77787ba`
- The board configuration includes `.config`, `include/configs/mx6ullevk.h`
  and `arch/arm/dts/imx6ull-14x14-evk-emmc.dts`.
- The archive adds `HP5000-BUILD.md` and `.scmversion`. The latter
  preserves the `-g99885ff3` version suffix when building outside Git.
- The translated board maintenance notes appear in a separate section
  at the end of `HP5000-BUILD.md`.
- See `Licenses/README`, `Licenses/` and the individual file notices.

## MCU Linux driver

- `mcu_driver.ko` version 1.0.5
- Base revision: `b12622aa18e687e2a56febae67a16484c5c8d444`
- The copy of `dts-overlay/hp5000.dts` matches the board device tree
  source in the Linux archive. Use the Linux archive to build the DTB.
- This archive covers the Linux driver only. The UART implementation in
  `my_uart/imx_uart.c` derives from Linux `drivers/tty/serial/imx.c` and
  retains the upstream notice. See `LICENSE`, `NOTICE` and the individual
  file headers.

## AIC USB drivers

- Base revision: `daf62ba30f11f093a7007f248ba3ea095bdedd24`
- Use the separate AIC archive to build `aic8800_fdrv.ko` 6.5.1,
  `aic_load_fw.ko` 2.1 and `aic_btusb.ko` 2.2.0. The Linux archive
  includes an earlier version of the Bluetooth driver (2.1.0).
- The two generated `rwnx_version_gen.h` headers use adjusted version
  banners. The module versions reported by `modinfo` are unchanged.
- The AIC archive already includes the changes in `reference-banner.patch`.
  See its `README.md` for details.
- See `COPYING`, `LICENSES/` and the individual file notices.

## License texts

The [GNU General Public License version 2](GPL-2.0.txt) is included for
reference. The original notices, other licenses and exceptions in the
source archives remain applicable.
