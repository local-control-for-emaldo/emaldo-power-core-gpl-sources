# Wireless firmware on the Emaldo Power Core (HP5000)

This page explains which Wi-Fi/Bluetooth firmware files the HP5000 board actually
needs, what is and is not legally redistributable, and how to pull firmware from
**your own** battery locally using `scripts/pull-device-firmware.sh`.

## 1. Hardware on the battery (verified read-only on a live Power Core)

A live Power Core (`PC1-BAK15-HS10`, kernel `5.4.70`, `/proc/version_kernel` `1.0.3`)
was inspected read-only over SSH:

- **Wi-Fi / Bluetooth chip: AIC8800D80 on USB** (USB VID:PID `a69c:8d81`, manufacturer
  string `AICSemi`, product `AIC 8800D80`).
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
- **Realtek firmware is NOT needed on this board.** `CONFIG_BT_RTKBTUSB=m` and the
  `rtl8723du` Wi-Fi driver exist in the kernel tree/config, but `rtk_btusb` and
  `rtl8723du` are **not loaded** on the battery and **no Realtek firmware files
  exist anywhere on its rootfs**.
- The cellular modem is a **SIMCom A76XX** (`1e0e:9011`), which boots from its own
  internal flash and requires no firmware files from Linux `/lib/firmware`.
- `/lib/firmware/regulatory.db*` and `/lib/crda/regulatory.bin` belong to Debian's
  **`wireless-regdb`** package, licensed under the **ISC license** — freely
  redistributable, and also installable directly with `apt-get install wireless-regdb`
  on Debian 11.

## 2. Legal status of redistribution

Owning a Power Core lets you **copy and use** its firmware files on your own machines
and your own batteries (local backup, building a replacement OS for your device,
repair/interoperability). **Publishing those files to the general public** (committing
them to a public git repo or uploading them to a public GitHub Release, even inside a
zip/tarball) is a separate right reserved to the copyright holder.

### (a) Redistributable now

- **`wireless-regdb` files** — ISC license; standard Debian files.
- **`fw_adid_8800d80_u02.bin` (battery copy)** — SHA-256
  `a526cbd02fcdc495f049f3ad6b5933cb08cd984b16790c716a060d582fee1a56`. This is
  **byte-for-byte identical** to `aic/aic8800d80/fw_adid_8800d80_u02.bin` in
  `linux-firmware`, which AIC Semiconductor itself placed under
  **`LICENSE.aic`** in October 2026.
  - `LICENSE.aic` (a copy is in [`../LICENSES/LICENSE.aic`](../LICENSES/LICENSE.aic))
    permits anyone to *"copy and redistribute this firmware unchanged, alone or with
    other materials, and use it on its intended hardware, worldwide, royalty-free"*,
    including mirroring, installation media, container/cloud images and reversible
    compression/packaging, provided `LICENSE.aic` is retained and the binary is
    unmodified.

### (b) `LICENSE.aic` does NOT cover the other battery files

AIC Semiconductor formally granted `LICENSE.aic` in `linux-firmware` commit
[`8d279b94`](https://git.kernel.org/pub/scm/linux/kernel/git/firmware/linux-firmware.git/commit/?id=8d279b943f1f55a9be0dfbe8df7329e4a233791f)
(signed off by three `@aicsemi.com` engineers), and the `WHENCE` entries list the
exact files covered by `LicenseRef-LICENSE.aic` in `aic/aic8800d80/`:

| File in `linux-firmware` (`LICENSE.aic`) | `linux-firmware` SHA-256 / size | Battery SHA-256 / size | Match? |
|---|---|---|---|
| `fw_adid_8800d80_u02.bin` (v6.9.1.1, `btaic` BT) | `a526cbd0…e1a56` (1,708 B) | `a526cbd0…e1a56` (1,708 B) | **YES — identical** |
| `fw_patch_8800d80_u02.bin` (v6.9.1.1, `btaic` BT) | `be3d13e5…18f` (28,468 B) | `0cd045e9…da4eb` (30,944 B) | No — different build |
| `fw_patch_table_8800d80_u02.bin` (v6.9.1.1, `btaic` BT) | `6fb9284b…a45` (23,272 B) | `788422a6…3cda2` (1,264 B) | No — different format/size |
| `fmacfw_8800d80_u02.bin` (v6.9.1.1, **SDIO** `aic` Wi-Fi) | `ea91583a…42` (332,536 B) | `2890acfe…406` (349,096 B, **USB** build) | No — USB vs SDIO build |
| `aic_userconfig_8800d80.txt` (upstream format) | `4dace88e…cc` (5,018 B) | `56c039d1…bdb` (2,724 B) | No — different config format |

Even though Emaldo's `fmacfw_8800d80_u02.bin` and AIC's `linux-firmware` copy both
contain the version banner string `v6.9.1.1`, they are different binaries built for
different bus/driver combinations. Because `LICENSE.aic` applies to *"this firmware"*
and forbids modification, it cannot be applied to different binary bytes just
because they share a filename.

The other blobs on the battery (`lmacfw_rf_8800d80_u02.bin`, the `_ipc` and `_h_`
images, `fw_patch_*_ext0.bin`, `fw_patch_*_u04.bin`, `calibmode_8800d80.bin`,
`fw_ble_scan_ad_filter.bin`) are **not in `linux-firmware` at all**.

### (c) Why vendor SDK repos (Radxa, Armbian, etc.) don't license them for us

These AIC files circulate widely in AIC vendor SDK drops and repos such as
`radxa-pkg/aic8800` (`src/USB/driver_fw/fw/aic8800D80/`), sometimes with blanket
`debian/copyright` labels like `License: GPL-2` on `src/*`. Those labels are added
by package maintainers and do **not** grant GPL rights over AIC's binary firmware:
AIC only confirmed to Radxa that its **driver source code** is GPL-2.0
(`radxa-pkg/aic8800#54`), never that firmware binaries are GPL.

When firmware redistribution terms were explicitly requested from Radxa in
[`radxa-pkg/aic8800#109`](https://github.com/radxa-pkg/aic8800/issues/109), Radxa's
maintainer **RadxaYuntian** answered on **2026-12-22**:

> *"License issue is a mess and I recommend following upstream driver development …
> We would want to switch to the upstream driver when it is ready to avoid
> maintaining this code base."*

So no authoritative redistribution grant exists today for the battery's other AIC
`.bin` blobs. That is why they are **not** committed to this repository.

## 3. Reference battery inventory (filenames, sizes and SHA-256 hashes)

For local verification by battery owners, here are the 15 files in
`/lib/firmware/aic8800D80/` on the reference Power Core (recorded read-only on
2026-12-28). These hashes are fingerprints/metadata, not firmware content.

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

## 4. Pulling firmware locally for your own battery

Use `scripts/pull-device-firmware.sh`. Everything it writes goes into
`firmware-local/` at the repository root by default (ignored by `.gitignore`, along
with `firmware-local.tar*` so you cannot accidentally commit tarballs of it).

### Option A — Pull from your own battery over SSH (read-only)

```sh
# If 'emaldo-battery' is in your ~/.ssh/config (default BATTERY_SSH):
./scripts/pull-device-firmware.sh

# Or specify SSH target and port explicitly:
BATTERY_SSH=root@192.168.1.50 BATTERY_PORT=59282 ./scripts/pull-device-firmware.sh

# Or write to another local directory:
./scripts/pull-device-firmware.sh --out /tmp/my-firmware --battery
```

What it does on the battery: runs only
`ssh ... 'tar -C /lib/firmware -chf - aic8800D80'` — it writes nothing to the
battery, changes no settings and restarts no services.

What it writes locally:

- `firmware-local/battery/lib/firmware/aic8800D80/` — the 15 files from your battery
- `firmware-local/battery/SHA256SUMS.aic8800d80` — a local checksum manifest

Compare against the reference table above with (example):

```sh
cd firmware-local/battery/lib/firmware/aic8800D80
sha256sum -c /path/to/SHA256SUMS.aic8800d80
```

Keep this directory **local**: use it on your own Power Core rootfs alongside your
locally built `aic_load_fw.ko`, `aic8800_fdrv.ko` and `aic_btusb.ko` (see `BUILD.md`
section 6) plus `wireless-regdb`. **Do not commit it or upload it to public releases.**

### Option B — Download AIC's `LICENSE.aic` files from official `linux-firmware`

If you are using **upstream/mainline** AIC drivers (or want a legally
redistributable set fetched straight from `linux-firmware` with `LICENSE.aic`
included and SHA-256-verified):

```sh
./scripts/pull-device-firmware.sh --linux-firmware
```

This downloads the 5 `WHENCE`-listed files plus `LICENSE.aic` from pinned
`linux-firmware` commit `9aaaf33adb15bf379f002eaf748fefc5cb67ef61` into
`firmware-local/linux-firmware/aic8800d80/` and verifies every hash.
Note: these are built for mainline `btaic` (Bluetooth) and `aic` (**SDIO** Wi-Fi)
drivers. Their `aic_userconfig` and patch-table formats are for upstream drivers —
do not assume they are drop-in replacements for Emaldo's USB vendor driver without
testing on your own unit.

### Option C — Both at once

```sh
./scripts/pull-device-firmware.sh --both
```

## 5. Getting public redistribution permission for the USB blobs

AIC Semiconductor has already shown willingness to license AIC8800D80 firmware for
redistribution (`LICENSE.aic`). The clean way to unlock public redistribution of
Emaldo's exact **USB** firmware builds is written confirmation from AIC that
`LICENSE.aic` covers those exact files (by SHA-256).

See [`aic-permission-email-draft.md`](aic-permission-email-draft.md) for a
ready-to-send request addressed to AIC's official `linux-firmware` sign-off contacts.
Until AIC confirms in writing, this repository will keep only redistributable files
in git.
