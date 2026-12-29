# AIC8800D80 USB firmware and configuration files (`LICENSE.aic`)

This directory contains AIC Semiconductor's **AIC8800D80 USB** Wi-Fi/Bluetooth
device firmware and text configuration files, as used on the **Emaldo Power Core**
(HP5000 board, USB ID `a69c:8d81`) with AIC's vendor Linux drivers
(`aic_load_fw` 2.1, `aic8800_fdrv` 6.5.1, `aic_btusb` 2.2.0).

- **Source of these copies:** pulled read-only from `/lib/firmware/aic8800D80/` on a
  live Emaldo Power Core battery (not part of Emaldo's GPL tarballs, but the exact
  runtime files shipped on the device).
- **License:** [`LICENSE.aic`](LICENSE.aic) (also in [`../../LICENSES/LICENSE.aic`](../../LICENSES/LICENSE.aic)).
- **Explicit permission from AIC Semiconductor:** on **2026-12-29**, AIC Semiconductor
  (`zhirunliu@aicsemi.com`) confirmed in writing that **all 15 files listed by SHA-256**
  in that correspondence — both the 13 `.bin` firmware blobs and the 2 `.txt`
  configuration files — may be redistributed unchanged under `LICENSE.aic`.
  - Full verbatim correspondence (AIC's confirmation and the original request):
    [`../../docs/aic-license-grant-email.md`](../../docs/aic-license-grant-email.md).
  - **Scope is hash-specific:** this permission covers **only** these exact files by
    their SHA-256 checksums. Do not substitute files with different hashes (e.g. from
    a different firmware release or SDK) and publish them as covered by this grant.
  - Verify the files in this directory with:
    ```sh
    sha256sum -c SHA256SUMS
    ```

## Terms to follow when redistributing

`LICENSE.aic` requires:

- Redistribute **unchanged** — **modification of the firmware binary is not permitted**.
  Likewise, under this specific hash-scoped grant, do not redistribute modified
  versions of the `.txt` config files under this grant (you may of course adjust
  config locally for your own device).
- **Retain `LICENSE.aic`** (and its copyright notice) with every copy or mirror. This
  directory already includes `LICENSE.aic`, so keeping it alongside the files satisfies this.
- Use is for the firmware's intended hardware (AIC8800D80), worldwide, royalty-free.

Note: `LICENSE.aic` does **not** contain a prohibition on reverse engineering,
decompilation or disassembly (only on *modification*). AIC approved the redistribution
request without any reverse-engineering restriction clause.

## Installing on a target rootfs

Copy the 15 firmware/config files (and `LICENSE.aic`) to `/lib/firmware/aic8800D80/`
on your target rootfs, together with the three AIC kernel modules built per
[`../../BUILD.md`](../../BUILD.md) section 6 and Debian's `wireless-regdb` package
(ISC license):

```sh
# Example, from this repository root (set ROOTFS to your target rootfs mount point):
ROOTFS=/path/to/target-rootfs
install -d -m 0755 "$ROOTFS/lib/firmware/aic8800D80"
for f in firmware/aic8800D80/*.bin firmware/aic8800D80/*.txt; do
    install -m 0644 "$f" "$ROOTFS/lib/firmware/aic8800D80/"
done
install -m 0644 firmware/aic8800D80/LICENSE.aic "$ROOTFS/lib/firmware/aic8800D80/"

# Copy the built modules from BUILD.md step 6's stage/lib/modules/5.4.70/
# into $ROOTFS/lib/modules/5.4.70/ and run depmod on the target (or with depmod -b).
```
