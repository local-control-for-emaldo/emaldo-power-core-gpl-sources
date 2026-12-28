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
- All files from the four `.tar.gz` archives are published **byte-for-byte
  unchanged**, with the **single exception** of one proprietary NXP firmware binary
  documented below (86,881 of 86,882 archived files are published verbatim).

## Licensing and omitted file

The source code is published under its original licenses — predominantly
GPL-2.0 (see `LICENSE`, each source tree's `COPYING` / `LICENSE` / `LICENSES` /
`Licenses` files, and individual file headers).

### Omitted: NXP SDMA firmware binary (`sdma-imx6q.bin`)

One file from Emaldo's archive is **not included** in this repository:

- Original path: `sources/linux-5.4.70-hp5000-1.0.3/lib/firmware/imx/sdma/sdma-imx6q.bin`
- SHA-256: `fffbd2913bdebd99392338cc884fb36b957f3db8963db5831067a915fd797a14`
  (2196 bytes, header version 3.3)

**Why it is omitted:** this is not GPL source code; it is a proprietary NXP SDMA
coprocessor firmware binary. The file is byte-for-byte identical to
`firmware/sdma/sdma-imx6q.bin` in NXP's official **`firmware-imx-7.8`** package
(`firmware-imx-7.8.bin`), which is distributed under NXP's **`LA_OPT_BASE_LICENSE`
(v26, June 2018)** (`SCR-firmware-imx.txt` lists `Outgoing License: LA_OPT_BASE_LICENSE`
and `Origin: NXP (proprietary)`).

Under `LA_OPT_BASE_LICENSE` §2.2, redistribution of this object code is permitted
**only "as part of, or embedded within, Authorized Systems … and not on a standalone
basis"** (an Authorized System being a product containing an NXP chip developed and
distributed by the licensee), and §3.2 expressly forbids any other distribution.
Publishing this binary as a standalone file in a public source repository is not
covered by that grant, and Emaldo cannot sublicense broader redistribution rights
from NXP.

This exact file also differs by **one byte** (offset `0x1C7`) from the
`imx/sdma/sdma-imx6q.bin` image in the public `linux-firmware` git repository,
which is licensed under `LICENSE.sdma-firmware` (redistributable in unmodified
binary form). Because `LICENSE.sdma-firmware` expressly ties its license/patent
grant to the firmware image submitted to `linux-firmware`, we do not rely on it
to cover this modified variant.

### Building without the omitted blob in git

The supplied kernel `.config` and `hp5000_config` (kept byte-identical to Emaldo's
release) contain:

```text
CONFIG_EXTRA_FIRMWARE="imx/sdma/sdma-imx6q.bin"
CONFIG_EXTRA_FIRMWARE_DIR="lib/firmware"
```

Before running `make` in the kernel tree, place an `sdma-imx6q.bin` file at
`lib/firmware/imx/sdma/sdma-imx6q.bin` yourself (the root `.gitignore` ignores this
path so it is not accidentally committed):

```sh
cd sources/linux-5.4.70-hp5000-1.0.3
mkdir -p lib/firmware/imx/sdma
# Option A: fetch NXP's redistributable SDMA firmware from the official linux-firmware repo
curl -sL "https://kernel.googlesource.com/pub/scm/linux/kernel/git/firmware/linux-firmware/+/refs/heads/main/imx/sdma/sdma-imx6q.bin?format=TEXT" \
  | base64 -d > lib/firmware/imx/sdma/sdma-imx6q.bin
```

(Option A downloads the current `linux-firmware` release under
`LICENSE.sdma-firmware`. Option B, for an exact byte-for-byte rebuild of Emaldo's
kernel configuration: download `firmware-imx-7.8.bin` from NXP, accept NXP's EULA,
and copy its `firmware/sdma/sdma-imx6q.bin` to the path above for local use on your
NXP-based board.)

Alternatively, if building for hardware whose on-chip SDMA ROM suffices for your
use case, you can adjust `CONFIG_EXTRA_FIRMWARE` locally (that changes the kernel
image from Emaldo's reference build).

## Firmware and software *not* included in Emaldo's package

For clarity, these items were **not** excluded by us — Emaldo's GPL package simply
does not contain them:

- **AIC Wi-Fi / Bluetooth device firmware blobs** (loaded at runtime from
  `/lib/firmware` by `aic_load_fw`): the AIC archive contains driver source code
  only. Its own `README.md` notes: *"The matching device firmware files must be
  supplied separately."*
- **Realtek USB Bluetooth patch/config files** loaded via `request_firmware()`
  (e.g. under `/lib/firmware/rtlbt/`). (The RTL8723DU Wi-Fi driver's `hal8723d_fw.c`
  header is explicitly licensed GPL-2.0 source and **is** included.)
- **Emaldo's proprietary user-space applications and cloud backend.** A GPL request
  to the kernel, kernel modules and U-Boot does not reach independent user-space
  applications; nothing in the package was withheld for this reason by us.

## Building

See [`BUILD.md`](BUILD.md). In short, everything under `sources/` is already
unpacked in the layout expected by Emaldo's build guide.
