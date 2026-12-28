# Emaldo Power Core GPL Sources (HP5000)

**Unofficial community archive — not endorsed by or affiliated with Emaldo.
Emaldo is a registered trademark of Dinsafer Innovation Co., Ltd.**

This repository contains the corresponding source code package that **Emaldo**
(Dinsafer Innovation Co., Ltd.) provided by email on **2026-12-28** in response to
a GPL source code request, for the **HP5000** board used in the **Emaldo Power Core**
(hardware `PC1-BAK15-HS10`).

In their cover email ([verbatim text](docs/original-package/EMAIL.md)), Emaldo
stated that materials retained for firmware v2.35.3 are incomplete, can no longer
be completed, and are no longer maintained, and supplied the complete
corresponding source code for their new firmware version, which they state has
been rolled out to all devices and is compatible with the `PC1-BAK15-HS10` hardware.

All nested archives have been **unpacked** into plain source directories in this
repository — no `.zip` or `.tar.gz` archives of source code are stored here. Hidden
files (such as `.config` and `.scmversion`) and symbolic links are preserved.

## Components

The four source trees from `sources/*.tar.gz` are unpacked side by side under
[`sources/`](sources/), so relative paths between them (for example
`../linux-5.4.70-hp5000-1.0.3` referenced by the AIC drivers) work unchanged:

| Directory under `sources/` | Component | Version / release | Source revision |
|---|---|---|---|
| `linux-5.4.70-hp5000-1.0.3/` | Linux kernel, device tree (`arch/arm/boot/dts/hp5000.dts`), Realtek USB Bluetooth (`rtk_bt*`), AIC Bluetooth 2.1.0, RTL8723DU Wi-Fi | Linux 5.4.70, HP5000 kernel release 1.0.3 | `df380902641eacce2d61c2a92e153c8bb1ce8ae1` |
| `u-boot-2021.04-hp5000-1.0.3/` | U-Boot bootloader and board configuration | U-Boot 2021.04, HP5000 bootloader release 1.0.3 | `99885ff336fc3069e5e98e0d0b95a09da77787ba` |
| `mcu_driver-1.0.5/` | MCU Linux character driver (`mcu_driver.ko`) | 1.0.5 | `b12622aa18e687e2a56febae67a16484c5c8d444` |
| `hp5000-aic-6.5.1-2.1-2.2.0-src/` | AIC Wi-Fi (`aic8800_fdrv`), firmware loader (`aic_load_fw`) and Bluetooth (`aic_btusb`) | 6.5.1 / 2.1 / 2.2.0 | `daf62ba30f11f093a7007f248ba3ea095bdedd24` |

Vendor documentation and notes:

- [`COMPONENTS.md`](COMPONENTS.md) — Emaldo's component and revision notes (verbatim).
- [`BUILD.md`](BUILD.md) — build guide adapted to this unpacked repository layout.
- [`docs/original-package/`](docs/original-package/) — Emaldo's original `README.md`,
  `BUILD.md`, `COMPONENTS.md`, `GPL-2.0.txt` and `SHA256SUMS`, kept byte-for-byte
  verbatim (so `SHA256SUMS` still verifies the original files in that folder), plus
  the cover email.

## Provenance and verification

- Outer archive received via WeTransfer: `wetransfer_gpl-source-code-request_2026-12-28_1109.zip`
- Inner archive: `Emaldo Power Core source.zip`
  - SHA-256: `13533a7373eb28caaaf5177648c203b699543ea59bae6cea02f9277c9363bf66`
  - Verified against Emaldo's accompanying `Emaldo Power Core source.zip.sha256` (matched).
- All four `sources/*.tar.gz` archives verified OK against Emaldo's `SHA256SUMS`.
- The AIC source tree's internal `SHA256SUMS` also verified OK after unpacking.
- All file and symlink paths from the four `.tar.gz` archives exist in this
  repository: **86,947 of the 86,948** original file/symlink entries are published
  **byte-for-byte identical** to Emaldo's archive. The single exception is
  `sdma-imx6q.bin`, which is NXP's redistributable `linux-firmware` version of that
  firmware (explained below).

## Licensing

The source code is published under its original licenses — predominantly
GPL-2.0 (see `LICENSE`, each source tree's `COPYING` / `LICENSE` / `LICENSES` /
`Licenses` files, and individual file headers).

### NXP SDMA firmware binary (`sdma-imx6q.bin`)

The supplied kernel `.config` and `hp5000_config` embed an NXP SDMA coprocessor
firmware file into `zImage`:

```text
CONFIG_EXTRA_FIRMWARE="imx/sdma/sdma-imx6q.bin"
CONFIG_EXTRA_FIRMWARE_DIR="lib/firmware"
```

`sdma-imx6q.bin` is **not GPL-licensed** — it is proprietary machine code for NXP's
SDMA coprocessor — so its redistribution terms matter:

- **What is committed at `lib/firmware/imx/sdma/sdma-imx6q.bin`:** NXP's **unmodified
  `linux-firmware` v3.3** image:
  - SHA-256: `9fe2157b94373d06ffdd9ee950ef50929110a1d8bd29af3f658f3b648433c535`
    (2196 bytes, git blob `f0b5252a6fc5f85aced28a5c43e7268340fe4d73`).
  - Submitted by NXP to `linux-firmware` in commit
    `3123d78e09d2f815de4d94aa35c07b3c0469c80e` (also on `NXP/linux-firmware` master).
  - Licensed under **`LICENSE.sdma-firmware`** (NXP, 2017), which at that commit was
    `LICENSE.sdma_firmware` (`WHENCE`: `Licence: Redistributable`). Both copies of
    the license are byte-identical and are included in
    [`LICENSES/LICENSE.sdma-firmware`](LICENSES/LICENSE.sdma-firmware) and next to
    the binary at `sources/linux-5.4.70-hp5000-1.0.3/lib/firmware/imx/sdma/LICENSE.sdma-firmware`.
  - `LICENSE.sdma-firmware` explicitly permits **reproduction and redistribution in
    binary form, without modification, for use solely in conjunction with a NXP
    chipset**, provided the copyright notice and disclaimer are reproduced with the
    distribution (done here), NXP's/suppliers' names are not used to endorse derived
    products (no endorsement is implied or made — NXP is not affiliated with this
    repository), and there is no reverse engineering, decompilation or disassembly
    of the blob.
  - **Result: the kernel builds out of the box**, with no manual download needed.

- **Why Emaldo's exact `sdma-imx6q.bin` bytes are not committed directly:**
  Emaldo's archive contained a variant with SHA-256
  `fffbd2913bdebd99392338cc884fb36b957f3db8963db5831067a915fd797a14` that is
  byte-for-byte identical to `firmware/sdma/sdma-imx6q.bin` in NXP's **`firmware-imx-7.8`**
  package. `firmware-imx-7.8` is distributed under NXP's **`LA_OPT_BASE_LICENSE`
  (v26, June 2018)** (`SCR-firmware-imx.txt`: `Outgoing License: LA_OPT_BASE_LICENSE`,
  `Origin: NXP (proprietary)`). Section 2.2 permits distribution of that object code
  **only "as part of, or embedded within, Authorized Systems … and not on a standalone
  basis"**, and §3.2 forbids distribution outside that express grant. Emaldo cannot
  grant us broader standalone redistribution rights from NXP. And
  `LICENSE.sdma-firmware` covers only the unmodified image submitted to
  `linux-firmware`, not a 1-byte-different file.

- **Generating Emaldo's exact bytes locally (for reproducible-build checks on NXP hardware):**
  The two images differ by **exactly one byte** — at zero-based offset `0x1C7`
  (decimal `455`), `0x7d` (in `linux-firmware` v3.3) becomes `0x7c` (in Emaldo's
  `firmware-imx-7.8` variant). An offset and a byte value are facts, not code, so
  [`scripts/make-emaldo-sdma.sh`](scripts/make-emaldo-sdma.sh) lets you patch a local
  copy of the redistributable `linux-firmware` image on your own machine instead of
  hunting for NXP's `firmware-imx-7.8` package:

  ```sh
  # Write a patched copy to ./sdma-imx6q-emaldo.bin (does not touch the build tree):
  ./scripts/make-emaldo-sdma.sh

  # Or swap it into lib/firmware/imx/sdma/ for a byte-identical Emaldo kernel build:
  ./scripts/make-emaldo-sdma.sh --in-place
  # ... build kernel ... then restore the unmodified tracked blob:
  git checkout -- sources/linux-5.4.70-hp5000-1.0.3/lib/firmware/imx/sdma/sdma-imx6q.bin
  ```

  The script checks SHA-256 before and after patching. **Important:** the patched
  output is for **local use with an NXP chipset** (such as running/building for your
  Power Core or verifying Emaldo's reference build). It is **not** covered by
  `LICENSE.sdma-firmware` and must **not** be redistributed standalone or committed
  to a public repository.

## Wireless device firmware and other items *not* in Emaldo's package

These items were **not** excluded by us — Emaldo's GPL package simply does not
contain them. Full details, hashes and legal analysis are in
[`docs/WIRELESS_FIRMWARE.md`](docs/WIRELESS_FIRMWARE.md).

- **AIC8800D80 Wi-Fi / Bluetooth device firmware.** Inspecting a live Power Core
  read-only confirmed the board's Wi-Fi/BT chip is **AIC8800D80 on USB**
  (`a69c:8d81`), running only `aic_load_fw` (2.1), `aic8800_fdrv` (6.5.1) and
  `aic_btusb` (2.2.0) with firmware from `/lib/firmware/aic8800D80/` (13 `.bin`
  blobs + 2 `.txt` configs). Emaldo's AIC source archive notes: *"The matching
  device firmware files must be supplied separately."*
  - **Redistribution status:** Most of Emaldo's exact AIC firmware files have
    **no redistribution license** we can rely on (they are proprietary AIC
    binaries with no license notice on the rootfs, and Radxa explicitly declined
    to confirm redistribution terms in `radxa-pkg/aic8800#109` on 2026-12-22).
    We therefore do **not** publish them. Copying them from **your own** battery
    for **local use on your own hardware** is fine.
  - **`LICENSE.aic` in `linux-firmware`:** AIC Semiconductor placed 5 AIC8800D80
    files under the redistributable **`LICENSE.aic`** in `linux-firmware` (Oct 2026).
    Only **`fw_adid_8800d80_u02.bin`** (`a526cbd0…`) is byte-identical to Emaldo's
    battery files — the others are SDIO/mainline builds, not Emaldo's USB builds.
  - **To get firmware locally without infringing copyright:** run
    [`scripts/pull-device-firmware.sh`](scripts/pull-device-firmware.sh). By default
    it pulls `/lib/firmware/aic8800D80` **read-only** from your own battery over SSH
    into `firmware-local/` (git-ignored). With `--linux-firmware` it downloads and
    SHA-256-verifies AIC's official `LICENSE.aic` files straight from
    `linux-firmware` (including `LICENSE.aic`). Never commit or publicly upload
    battery-pulled AIC blobs (even in a release zip).
  - **Permission request to AIC:** A ready-to-send email requesting AIC confirm
    `LICENSE.aic` (or equivalent permission) for Emaldo's exact USB firmware hashes
    is at [`docs/aic-permission-email-draft.md`](docs/aic-permission-email-draft.md).
- **Realtek firmware is not needed on the battery:** although `CONFIG_BT_RTKBTUSB=m`
  builds `rtk_btusb.ko` and the RTL8723DU driver is in the kernel tree (with GPL-2.0
  `hal8723d_fw.c` included), neither module is loaded on the Power Core battery and
  no Realtek firmware files exist on its rootfs.
- **Regulatory database:** `regulatory.db*` / `regulatory.bin` are Debian's
  `wireless-regdb` package (**ISC license**, freely redistributable, or just
  `apt-get install wireless-regdb`).
- **Emaldo's proprietary user-space applications and cloud backend.** A GPL request
  to the kernel, kernel modules and U-Boot does not reach independent user-space
  applications; nothing in the package was withheld for this reason by us.

## Building

See [`BUILD.md`](BUILD.md). In short, everything under `sources/` is already
unpacked in the layout expected by Emaldo's build guide.
