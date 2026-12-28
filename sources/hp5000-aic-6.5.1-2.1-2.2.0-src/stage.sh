#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
# Create a fresh staging tree. Never operate directly on a running system.
set -eu
cd "$(dirname "$0")"
: "${DESTDIR:?Set DESTDIR to a new absolute staging path}"
case "$DESTDIR" in /*) ;; *) echo "DESTDIR must be absolute" >&2; exit 1 ;; esac
set -- drivers/net/wireless/aic8800/aic8800_fdrv/aic8800_fdrv.ko drivers/net/wireless/aic8800/aic_load_fw/aic_load_fw.ko drivers/bluetooth/aic_btusb/aic_btusb.ko
for file do test -s "$file" || { echo "Run build.sh first" >&2; exit 1; }; done
mkdir -- "$DESTDIR"
out="$DESTDIR/lib/modules/5.4.70"
mkdir -p -- "$out"
install -m 0644 "$@" "$out/"
