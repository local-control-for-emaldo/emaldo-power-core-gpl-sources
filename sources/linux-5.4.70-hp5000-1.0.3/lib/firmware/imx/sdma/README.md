# `sdma-imx6q.bin` is intentionally not committed here

In Emaldo's original source archive (`linux-5.4.70-hp5000-1.0.3.tar.gz`), this
directory contained `sdma-imx6q.bin` (2196 bytes, SHA-256
`fffbd2913bdebd99392338cc884fb36b957f3db8963db5831067a915fd797a14`).

That binary is proprietary NXP SDMA firmware. It is byte-identical to
`firmware/sdma/sdma-imx6q.bin` from NXP's `firmware-imx-7.8` package, which is
distributed under NXP's `LA_OPT_BASE_LICENSE` (`SCR-firmware-imx.txt`:
`Outgoing License: LA_OPT_BASE_LICENSE`, `Origin: NXP (proprietary)`). Section 2.2
of that license allows redistribution of the object code only embedded within an
Authorized System, **not on a standalone basis**, and §3.2 forbids unpermitted
distribution. Publishing the file standalone in a public source repository is
therefore not permitted by its license.

The supplied `.config` and `hp5000_config` have:

```text
CONFIG_EXTRA_FIRMWARE="imx/sdma/sdma-imx6q.bin"
CONFIG_EXTRA_FIRMWARE_DIR="lib/firmware"
```

so the kernel build expects this file to exist locally at
`lib/firmware/imx/sdma/sdma-imx6q.bin`.

To build, download a copy yourself into this directory before running `make`
(this directory's parent repository ignores `sdma-imx6q.bin` in `.gitignore`):

```sh
# From this repository root:
cd sources/linux-5.4.70-hp5000-1.0.3/lib/firmware/imx/sdma
curl -sL "https://kernel.googlesource.com/pub/scm/linux/kernel/git/firmware/linux-firmware/+/refs/heads/main/imx/sdma/sdma-imx6q.bin?format=TEXT" \
  | base64 -d > sdma-imx6q.bin
```

That command fetches the current `linux-firmware` SDMA firmware for i.MX, which NXP
distributes under the redistributable `LICENSE.sdma-firmware` terms (redistribution
in unmodified binary form for use with an NXP chipset, with notice).

For a byte-identical match to Emaldo's original `sdma-imx6q.bin` (SHA-256 above),
extract `firmware/sdma/sdma-imx6q.bin` locally from NXP's `firmware-imx-7.8.bin`
package (after accepting NXP's EULA) and place it here for your local builds on
NXP hardware.
