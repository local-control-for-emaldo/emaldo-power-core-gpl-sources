# Wireless firmware on the Emaldo Power Core (HP5000)

This page documents which Wi-Fi/Bluetooth firmware the HP5000 board actually needs,
its license status, and how to install or locally back it up.

## 1. Hardware on the battery (verified read-only on a live Power Core)

A live Power Core (`PC1-BAK15-HS10`, kernel `5.4.70`, `/proc/version_kernel` `1.0.3`)
was inspected read-only over SSH:

- **Wi-Fi / Bluetooth chip: AIC8800D80 on USB** (USB VID:PID `a69c:8d81`, manufacturer
  `AICSemi`, product `AIC 8800D80`).
- At boot, `/etc/systemd/system/aic8800_module_load.service` runs
  `/usr/bin/modules_setup`, which runs:
  ```sh
  insmod /lib/modules/5.4.70/aic_load_fw.ko
  insmod /lib/modules/5.4.70/aic8800_fdrv.ko
  insmod /lib/modules/5.4.70/aic_btusb.ko
  ```
  Only those three AIC modules are loaded (`lsmod`).
- The driver loads its device firmware from **`/lib/firmware/aic8800D80/`**
  (`CONFIG_AIC_FW_PATH = "/lib/firmware/aic8800D80"` in the AIC Makefile).
- **Realtek firmware is NOT needed on this board.** Although `CONFIG_BT_RTKBTUSB=m`
  and `rtl8723du` exist in the kernel tree/config, neither module is loaded on the
  battery and **no Realtek firmware files exist anywhere on its rootfs**.
- The cellular modem is a **SIMCom A76XX** (`1e0e:9011`), which boots from its own
  internal flash and requires no firmware files from Linux `/lib/firmware`.
- `/lib/firmware/regulatory.db*` and `/lib/crda/regulatory.bin` belong to Debian's
  **`wireless-regdb`** package (**ISC license** — freely redistributable, or simply
  install with `apt-get install wireless-regdb`).

## 2. Licensing status and inclusion in this repository

### Included now: all 15 AIC8800D80 files under `LICENSE.aic`

Emaldo's GPL tarballs contained the AIC driver *source code* only, not the device
firmware. We have now included the **15 runtime files** from `/lib/firmware/aic8800D80/`
in **[`../firmware/aic8800D80/`](../firmware/aic8800D80/)**, unchanged, under
**[`LICENSE.aic`](../LICENSES/LICENSE.aic)** (`LICENSE.aic` is included inside that
firmware directory as well).

**Permission from AIC Semiconductor (2026-12-29):** although AIC's October 2026
`linux-firmware` submission placed only 5 AIC8800D80 files under `LICENSE.aic` (of
which only `fw_adid_8800d80_u02.bin` was byte-identical to Emaldo's USB builds — the
rest were SDIO/mainline builds), AIC Semiconductor subsequently gave **explicit
written confirmation** that all 15 files listed in our request (all 13 `.bin` files
and both `.txt` configuration files) may be redistributed unchanged under
`LICENSE.aic`.

- Written by: `zhirunliu@aicsemi.com` (one of the `@aicsemi.com` sign-offs on the
  official `LICENSE.aic` `linux-firmware` commit `8d279b94`), on 2026-12-29.
- Full verbatim correspondence: [`aic-license-grant-email.md`](aic-license-grant-email.md).
- AIC's grant is explicitly **hash-specific**: *"This grant applies only to the files
  listed by SHA-256 hash in this email."*

`LICENSE.aic` permits copying and redistributing **unchanged**, alone or with other
materials, worldwide and royalty-free (including mirroring, installation media,
container/cloud images and reversible compression/packaging), and includes a patent
grant. Its conditions are:

1. **No modification** of the firmware binary — and for this hash-specific grant,
   only the exact listed file hashes are covered.
2. **Retain `LICENSE.aic`** (with its copyright notice) with every distribution.
   `firmware/aic8800D80/LICENSE.aic` satisfies this automatically when the folder
   is kept together.
3. Use is on its intended hardware (AIC8800D80).

Note on reverse engineering: `LICENSE.aic` does **not** contain a reverse-engineering,
decompilation or disassembly prohibition — only a ban on *modification*. Our request
to AIC deliberately omitted any reverse-engineering promise, and AIC approved it.

### Background: why vendor SDK repos alone weren't sufficient before AIC's grant

The same AIC `.bin` files circulate in AIC SDK drops and repos such as
`radxa-pkg/aic8800`, which have blanket `GPL-2`/`GPL-3+` `debian/copyright` labels on
`src/*`. Those labels come from package maintainers and do not license AIC's binary
firmware as GPL (AIC confirmed GPL-2.0 for **driver source code** in `radxa-pkg/aic8800#54`,
not firmware). When firmware redistribution terms were requested in
[`radxa-pkg/aic8800#109`](https://github.com/radxa-pkg/aic8800/issues/109), Radxa's
maintainer answered on 2026-12-22: *"License issue is a mess and I recommend following
upstream driver development…"*. Getting direct confirmation from AIC Semiconductor
resolved this cleanly for these exact 15 files.

## 3. Licensed files and SHA-256 checksums

These are the **exact 15 SHA-256 hashes covered by AIC's grant** (identical to
`../firmware/aic8800D80/SHA256SUMS` — verify with `sha256sum -c SHA256SUMS` inside
that directory):

| File | Size (bytes) | SHA-256 |
|---|---:|---|
| `aic_powerlimit_8800d80.txt` | 3,303 | `00c6e0a326ba67d7dc2fb28079e5f8e53aa2e4abe59603e5fb2b43db503e2324` |
| `aic_userconfig_8800d80.txt` | 2,724 | `56c039d10af63c888b18890f508968a143f034de279fd2c4ec7ee65133e3dbdb` |
| `calibmode_8800d80.bin` | 17,076 | `4ede0b9c1a224aca0d37de4968d8b034c07629b2d77eaaa91a4d2103d56879b6` |
| `fmacfw_8800d80_h_u02.bin` | 348,960 | `abdbd102c6129a8b10fb3c1ea120765c8b6a398500a50f198d7a131ff51bbaf7` |
| `fmacfw_8800d80_h_u02_ipc.bin` | 343,676 | `77b896c79138927c856e171b0b80b2c9317f8c7e1dace6c3aca7e6251c2749ab` |
| `fmacfw_8800d80_u02.bin` | 349,096 | `2890acfe553cb22b6a6f1b9d0d01d651ff491b0db827e32f26b1741d5b255406` |
| `fmacfw_8800d80_u02_ipc.bin` | 343,812 | `4bbc8454e0b0019f367fedbabbd35962cfee66ba9b159de2a5db1c58c9238f2c` |
| `fw_adid_8800d80_u02.bin` | 1,708 | `a526cbd02fcdc495f049f3ad6b5933cb08cd984b16790c716a060d582fee1a56` |
| `fw_ble_scan_ad_filter.bin` | 371,284 | `9cc0dde69252c2f9ed281195a638878991cc54d88c86bbbbed89d64ab9fc7317` |
| `fw_patch_8800d80_u02.bin` | 30,944 | `0cd045e94e225d7dfe2e14c0bd5045db76e68b2c7a41278885ca75c1908da4eb` |
| `fw_patch_8800d80_u02_ext0.bin` | 13,296 | `73e86a5d8a4a79463763f35de708102e67125e2a83d2d2a356faab5dcacc786a` |
| `fw_patch_8800d80_u04.bin` | 4,800 | `3e3f966e18610f5cb154a47a884c8a805e9307223df3e17a703582778f162337` |
| `fw_patch_table_8800d80_u02.bin` | 1,264 | `788422a697a5ae3b9eb4fdca85c40ba20ea7da2bcdc78cd20690aa0c6eb3cda2` |
| `fw_patch_table_8800d80_u04.bin` | 416 | `6d7862576f665aa4a73ae4728ff418870c784fc6e2b965ed0417396fd7d5d9e2` |
| `lmacfw_rf_8800d80_u02.bin` | 275,578 | `b951a07f7e48a356a78049ef4f15fb2f4fe383bf589d7198d8405a2310ca60d8` |

## 4. Using the firmware on a target rootfs

For normal builds, **you do not need to pull anything from a battery** — the licensed
files are already in [`../firmware/aic8800D80/`](../firmware/aic8800D80/).

To place them on a target rootfs (Debian 11, kernel `5.4.70`):

```sh
ROOTFS=/path/to/target-rootfs
install -d -m 0755 "$ROOTFS/lib/firmware/aic8800D80"
for f in firmware/aic8800D80/*.bin firmware/aic8800D80/*.txt; do
    install -m 0644 "$f" "$ROOTFS/lib/firmware/aic8800D80/"
done
install -m 0644 firmware/aic8800D80/LICENSE.aic "$ROOTFS/lib/firmware/aic8800D80/"
```

Also install on the target rootfs:

1. The three AIC modules built in `BUILD.md` step 6 (`aic_load_fw.ko`, `aic8800_fdrv.ko`,
   `aic_btusb.ko` — from `stage/lib/modules/5.4.70/` or built locally into
   `lib/modules/5.4.70/` as expected by `/usr/bin/modules_setup`), plus `depmod -a 5.4.70`
   on the target.
2. Debian's `wireless-regdb` package (`regulatory.db`, `regulatory.db.p7s` in
   `/lib/firmware/`).
3. For reference, Emaldo's boot-time load script is `/usr/bin/modules_setup` run by
   `aic8800_module_load.service` (see `BUILD.md` / kernel modules).

## 5. Pulling from another battery locally (backup or verifying your unit)

Battery owners can still pull their own battery's `/lib/firmware/aic8800D80/`
read-only over SSH for local backup or to compare hashes:

```sh
./scripts/pull-device-firmware.sh                  # default target: BATTERY_SSH=emaldo-battery
BATTERY_SSH=root@192.168.1.50 BATTERY_PORT=59282 ./scripts/pull-device-firmware.sh
```

This writes into `firmware-local/` (excluded by `.gitignore`) and writes a local
`SHA256SUMS.aic8800d80` manifest. Compare it with the hashes in section 3:

- If **all 15 hashes match** the table above, those exact files are covered by AIC's
  `LICENSE.aic` grant and you may redistribute them unchanged with `LICENSE.aic`
  (they are already in `firmware/aic8800D80/` in this repo).
- If **any hash differs**, that file is **not** covered by this grant — keep it for
  local use only, do not commit or publish it without separate permission from AIC.

You can also fetch AIC's upstream `linux-firmware` set (for mainline drivers) with
`./scripts/pull-device-firmware.sh --linux-firmware`, which verifies SHA-256s and
retains `LICENSE.aic` (those files are for mainline `btaic`/`aic` SDIO drivers and
differ from Emaldo's USB builds, except `fw_adid_8800d80_u02.bin`).
