#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
#
# pull-device-firmware.sh — assemble wireless firmware LOCALLY on your own machine.
#
# Two completely separate sources, kept in separate subdirectories:
#
#   1. --battery (default):
#      Copies /lib/firmware/aic8800D80 from YOUR OWN Emaldo Power Core over SSH
#      (read-only on the battery: runs only 'tar -C /lib/firmware -chf - aic8800D80').
#      Nothing is written, installed or restarted on the battery.
#      Legal basis: you are making a local copy from a device you own for your
#      own local builds / backup. Output goes to git-ignored firmware-local/ to
#      prevent accidentally committing unverified firmware versions. Note: the
#      exact 15 hashes licensed by AIC Semiconductor are already shipped in
#      firmware/aic8800D80/ under LICENSE.aic (see docs/WIRELESS_FIRMWARE.md);
#      only those exact SHA-256s may be published — other hashes are local-only
#      unless AIC grants permission separately.
#
#   2. --linux-firmware:
#      Downloads AIC Semiconductor's official AIC8800D80 v6.9.1.1 files that were
#      submitted to linux-firmware under LICENSE.aic, plus LICENSE.aic itself,
#      and verifies their SHA-256 hashes. LICENSE.aic explicitly permits
#      redistribution unchanged with its notice retained.
#
# Default output directory: <repo>/firmware-local/ (excluded by .gitignore).

set -eu

REPO_ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
OUT_DIR="$REPO_ROOT/firmware-local"
MODE="battery"
BATTERY_SSH="${BATTERY_SSH:-emaldo-battery}"
BATTERY_PORT="${BATTERY_PORT:-}"

LFW_COMMIT="9aaaf33adb15bf379f002eaf748fefc5cb67ef61"
LFW_BASE="https://kernel.googlesource.com/pub/scm/linux/kernel/git/firmware/linux-firmware/+/$LFW_COMMIT"

usage() {
    cat <<EOF
Usage: $0 [MODE] [--out DIR]

Modes (default: --battery):
  --battery         Pull /lib/firmware/aic8800D80 from your own battery via SSH
                    (read-only). Env vars:
                      BATTERY_SSH=emaldo-battery   SSH host or user@host
                      BATTERY_PORT=<port>          optional SSH port override
                                                   (otherwise ~/.ssh/config is used)
  --linux-firmware  Download AIC's official LICENSE.aic-covered files from
                    linux-firmware (pinned to commit $LFW_COMMIT)
                    and verify their SHA-256 hashes.
  --both            Do both into separate subdirectories.

Options:
  --out DIR         Output directory (default: $REPO_ROOT/firmware-local)
  -h, --help        Show this help.

Note: the 15 firmware/config files already licensed by AIC are shipped in
firmware/aic8800D80/ in this repo. Only hashes listed in docs/WIRELESS_FIRMWARE.md
section 3 are covered by that license — other pulled hashes are for LOCAL USE only.
EOF
}

while [ "$#" -gt 0 ]; do
    case "$1" in
        --battery)
            MODE="battery"
            ;;
        --linux-firmware)
            MODE="linux-firmware"
            ;;
        --both)
            MODE="both"
            ;;
        --out)
            if [ "$#" -lt 2 ]; then
                echo "error: --out requires a directory argument" >&2
                exit 2
            fi
            OUT_DIR="$2"
            shift
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            echo "error: unknown argument: $1" >&2
            usage >&2
            exit 2
            ;;
    esac
    shift
done

case "$BATTERY_PORT" in
    ""|*[!0-9]*)
        if [ -n "$BATTERY_PORT" ]; then
            echo "error: BATTERY_PORT must be a number" >&2
            exit 2
        fi
        ;;
esac

fetch_linux_firmware() {
    DEST="$OUT_DIR/linux-firmware/aic8800d80"
    mkdir -p "$DEST"

    echo "Downloading AIC8800D80 LICENSE.aic files from linux-firmware (commit $LFW_COMMIT)..."
    TMPD=$(mktemp -d "${TMPDIR:-/tmp}/lfw-aic.XXXXXX")
    trap 'rm -rf "$TMPD"' EXIT HUP INT TERM

    for item in \
        "LICENSES/LICENSE.aic:LICENSE.aic" \
        "aic/aic8800d80/aic_userconfig_8800d80.txt:aic_userconfig_8800d80.txt" \
        "aic/aic8800d80/fmacfw_8800d80_u02.bin:fmacfw_8800d80_u02.bin" \
        "aic/aic8800d80/fw_adid_8800d80_u02.bin:fw_adid_8800d80_u02.bin" \
        "aic/aic8800d80/fw_patch_8800d80_u02.bin:fw_patch_8800d80_u02.bin" \
        "aic/aic8800d80/fw_patch_table_8800d80_u02.bin:fw_patch_table_8800d80_u02.bin"
    do
        src="${item%%:*}"
        dst="${item##*:}"
        curl -sfL "$LFW_BASE/$src?format=TEXT" | base64 -d > "$TMPD/$dst"
    done

    ( cd "$TMPD" && sha256sum -c - <<'SUMS'
32abfdc0476b2ddb9942d01b0fbe798a581d4618c88931d50d8e0e8ab142f513  LICENSE.aic
4dace88ec62c6c6565a84e22c899c61d639f3401fa365e379ce53782d74fdfcc  aic_userconfig_8800d80.txt
ea91583a4b0004d8e8e7fb304b49a85df9468ddca42fb52841e37c7bb825de42  fmacfw_8800d80_u02.bin
a526cbd02fcdc495f049f3ad6b5933cb08cd984b16790c716a060d582fee1a56  fw_adid_8800d80_u02.bin
be3d13e5cf1adb18a57dc829da34f6bf9450ace5c92b8d9baa39f55ba310318f  fw_patch_8800d80_u02.bin
6fb9284b3d1d6ba88e1495adce7c2da02c0cc8cd0df83a6ca23c2f8a5f0d8a45  fw_patch_table_8800d80_u02.bin
SUMS
    )

    cp "$TMPD"/* "$DEST/"
    rm -rf "$TMPD"
    trap - EXIT HUP INT TERM

    echo
    echo "Verified files written to: $DEST"
    echo "License: LICENSE.aic (retained in the same directory)."
    echo "NOTE: These are AIC's v6.9.1.1 images for mainline btaic (BT) and aic (SDIO Wi-Fi)."
    echo "Only fw_adid_8800d80_u02.bin is byte-identical to Emaldo's battery files."
    echo "aic_userconfig_8800d80.txt uses the upstream format, and fmacfw/patch files"
    echo "differ from Emaldo's USB vendor-driver builds — intended for upstream drivers."
}

pull_battery() {
    if ! command -v ssh >/dev/null 2>&1; then
        echo "error: 'ssh' is required for --battery" >&2
        exit 1
    fi

    DEST="$OUT_DIR/battery/lib/firmware"
    mkdir -p "$DEST"

    TMP_TAR=$(mktemp "${TMPDIR:-/tmp}/battery-fw.XXXXXX.tar")
    trap 'rm -f "$TMP_TAR"' EXIT HUP INT TERM

    echo "Pulling /lib/firmware/aic8800D80 read-only from battery SSH target '$BATTERY_SSH'..."
    echo "(Running only: tar -C /lib/firmware -chf - aic8800D80 — nothing modified on the battery.)"

    if [ -n "$BATTERY_PORT" ]; then
        ssh -o BatchMode=yes -p "$BATTERY_PORT" "$BATTERY_SSH" 'tar -C /lib/firmware -chf - aic8800D80' > "$TMP_TAR"
    else
        ssh -o BatchMode=yes "$BATTERY_SSH" 'tar -C /lib/firmware -chf - aic8800D80' > "$TMP_TAR"
    fi

    if [ ! -s "$TMP_TAR" ]; then
        echo "error: received empty archive from battery" >&2
        exit 1
    fi

    tar -C "$DEST" -xf "$TMP_TAR"
    rm -f "$TMP_TAR"
    trap - EXIT HUP INT TERM

    if [ ! -s "$DEST/aic8800D80/fmacfw_8800d80_u02.bin" ] || [ ! -s "$DEST/aic8800D80/fw_adid_8800d80_u02.bin" ]; then
        echo "error: expected AIC8800D80 firmware files were not found after extraction" >&2
        exit 1
    fi

    ( cd "$DEST/aic8800D80" && sha256sum ./* ) > "$OUT_DIR/battery/SHA256SUMS.aic8800d80"

    COUNT=$(ls -1 "$DEST/aic8800D80" | wc -l)
    echo
    echo "Pulled $COUNT files into: $DEST/aic8800D80/"
    echo "Local checksum manifest: $OUT_DIR/battery/SHA256SUMS.aic8800d80"
    echo "(You can verify against the reference battery hashes in docs/WIRELESS_FIRMWARE.md.)"
    echo "Regulatory database: install Debian's 'wireless-regdb' package (ISC license) if building a rootfs."
    echo
    echo "NOTE: Only the exact 15 SHA-256s listed in docs/WIRELESS_FIRMWARE.md (already"
    echo "shipped in firmware/aic8800D80/) are licensed for public redistribution under"
    echo "LICENSE.aic. Any pulled file with a different hash is for LOCAL USE only —"
    echo "do not commit or publish it without separate permission from AIC."
}

case "$MODE" in
    battery)
        pull_battery
        ;;
    linux-firmware)
        fetch_linux_firmware
        ;;
    both)
        pull_battery
        echo "------------------------------------------------------------"
        fetch_linux_firmware
        ;;
esac
