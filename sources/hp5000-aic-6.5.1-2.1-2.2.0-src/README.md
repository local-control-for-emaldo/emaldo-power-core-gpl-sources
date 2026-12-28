# HP5000 AIC USB driver sources

This archive builds three external modules for Linux 5.4.70 on the
HP5000 board (ARM i.MX6ULL).

| Module | Function | Version reported by `modinfo` |
|---|---|---|
| `aic8800_fdrv.ko` | Wi-Fi | 6.5.1 |
| `aic_load_fw.ko` | Firmware loader | 2.1 |
| `aic_btusb.ko` | Bluetooth | 2.2.0 |

The driver sources are based on revision
`daf62ba30f11f093a7007f248ba3ea095bdedd24`. The included
`hp5000_config` comes from the target kernel revision
`df380902641eacce2d61c2a92e153c8bb1ce8ae1`.

## Version strings and source changes

The two generated `rwnx_version_gen.h` headers use the same
`RWNX_VERS_BANNER` string. The Wi-Fi banner matches the reference
Wi-Fi module. The loader banner was inferred from a comparison of
`srcversion` values.

Wi-Fi logs and driver queries can show `rwnx v6.4.3.0`. The module
versions reported by `modinfo` remain `6.5.1` for Wi-Fi and `2.1`
for the loader.

[reference-banner.patch](reference-banner.patch) documents the changes.
They are already applied. Do not apply the patch again.

## Prepare the build

Use a case-sensitive Linux filesystem and paths without spaces. Extract
the AIC and Linux archives into the same parent directory. Run the
commands in order from the AIC source root in one shell. Put the ARM
hard-float cross compiler on your `PATH`. The examples were tested with
Linaro GCC 6.5.0 (2018.12). The checks use `modinfo` from kmod.

```sh
set -eu
sha256sum -c SHA256SUMS
KERNEL_DIR=$(cd ../linux-5.4.70-hp5000-1.0.3 && pwd)
export KERNEL_DIR
export ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf- LOCALVERSION=""
"${CROSS_COMPILE}gcc" --version
cmp hp5000_config "$KERNEL_DIR/.config"
```

If the kernel tree is elsewhere, set `KERNEL_DIR` to its absolute path
in the block above. If the configuration comparison fails, check the
kernel revision and configuration before continuing.

### Build the kernel only if needed

Skip this command if you have already completed the matching kernel
build. Otherwise, run it once using the supplied kernel configuration.

```sh
make -C "$KERNEL_DIR" ARCH=arm CROSS_COMPILE="$CROSS_COMPILE" LOCALVERSION="" -j8 all
```

Keep the generated headers and `Module.symvers`. The configuration
enables `CONFIG_MODVERSIONS`, so `modules_prepare` alone is insufficient.

## Build and stage the modules

Use a fresh destination for each staging run. The script creates
`stage/` and stops if that directory already exists.

```sh
test -s "$KERNEL_DIR/Module.symvers"
sh ./build.sh
DESTDIR="$PWD/stage" sh ./stage.sh
for module in aic8800_fdrv aic_load_fw aic_btusb; do
    file="stage/lib/modules/5.4.70/$module.ko"
    test -s "$file"
    printf '%s ' "$module"
    modinfo -F version "$file"
done
```

Compare the printed versions with the table above. The Linux archive
also contains an older `aic_btusb` (2.1.0). Keep it separate from the
2.2.0 module built here.

The scripts build and stage modules locally. They do not load modules,
install firmware or write to a device. The matching device firmware
files must be supplied separately.

## License notices

The three modules declare `MODULE_LICENSE("GPL")`. See [COPYING](COPYING),
the `LICENSES/` directory and the notices in the individual source files
for licensing information.
