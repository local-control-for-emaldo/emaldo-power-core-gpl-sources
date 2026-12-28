#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
#
# Generate Emaldo's exact sdma-imx6q.bin binary LOCALLY from NXP's unmodified
# linux-firmware v3.3 image, for local builds and build-reproducibility checks
# on NXP-chipset hardware.
#
# The input is the unmodified NXP "sdma-imx6q.bin" v3.3 image submitted by NXP to
# linux-firmware in commit 3123d78e09d2f815de4d94aa35c07b3c0469c80e, redistributed
# here under LICENSE.sdma-firmware (see LICENSES/LICENSE.sdma-firmware).
#
# The ONLY difference between that image and the variant shipped by Emaldo (which
# matches NXP's proprietary firmware-imx-7.8 package byte-for-byte) is one byte:
#   zero-based offset 0x1C7 (decimal 455): 0x7d -> 0x7c
#
# NOTE: LICENSE.sdma-firmware permits redistributing the UNMODIFIED image. The
# modified output produced by this script is NOT covered by that license's
# redistribution grant and is NOT committed to this repository. Keep the output
# for local use with an NXP chipset (e.g. building/running on your Power Core or
# comparing against Emaldo's reference build) — do not redistribute the patched
# binary standalone.

set -eu

REPO_ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
INPUT="$REPO_ROOT/sources/linux-5.4.70-hp5000-1.0.3/lib/firmware/imx/sdma/sdma-imx6q.bin"

EXPECTED_IN="9fe2157b94373d06ffdd9ee950ef50929110a1d8bd29af3f658f3b648433c535"
EXPECTED_OUT="fffbd2913bdebd99392338cc884fb36b957f3db8963db5831067a915fd797a14"

usage() {
    cat <<EOF
Usage:
  $0 [OUTPUT_FILE]   Write patched binary to OUTPUT_FILE (default: ./sdma-imx6q-emaldo.bin)
  $0 --in-place      Replace the kernel tree's lib/firmware/imx/sdma/sdma-imx6q.bin
                     locally so 'make' embeds Emaldo's exact firmware bytes.
                     Restore afterwards with:
                       git checkout -- sources/linux-5.4.70-hp5000-1.0.3/lib/firmware/imx/sdma/sdma-imx6q.bin
EOF
}

MODE="write"
case "${1-}" in
    -h|--help)
        usage
        exit 0
        ;;
    --in-place)
        if [ "$#" -ne 1 ]; then
            usage >&2
            exit 2
        fi
        MODE="in-place"
        OUT="$INPUT"
        ;;
    "")
        OUT="./sdma-imx6q-emaldo.bin"
        ;;
    *)
        if [ "$#" -ne 1 ]; then
            usage >&2
            exit 2
        fi
        OUT="$1"
        ;;
esac

if [ ! -f "$INPUT" ]; then
    echo "error: input firmware not found: $INPUT" >&2
    exit 1
fi

IN_SHA=$(sha256sum "$INPUT" | cut -d' ' -f1)
if [ "$IN_SHA" != "$EXPECTED_IN" ]; then
    if [ "$IN_SHA" = "$EXPECTED_OUT" ] && [ "$MODE" = "in-place" ]; then
        echo "Kernel tree already contains the Emaldo variant ($EXPECTED_OUT); nothing to do."
        exit 0
    fi
    echo "error: $INPUT is not the unmodified linux-firmware v3.3 image" >&2
    echo "       expected SHA-256: $EXPECTED_IN" >&2
    echo "       actual SHA-256:   $IN_SHA" >&2
    echo "Restore it with: git checkout -- sources/linux-5.4.70-hp5000-1.0.3/lib/firmware/imx/sdma/sdma-imx6q.bin" >&2
    exit 1
fi

if [ "$MODE" = "write" ] && [ -e "$OUT" ]; then
    echo "error: output file already exists: $OUT (refusing to overwrite; remove it or pass another path)" >&2
    exit 1
fi

OUT_DIR=$(dirname -- "$OUT")
TMP=$(mktemp "$OUT_DIR/.sdma-imx6q.XXXXXX")
trap 'rm -f "$TMP"' EXIT HUP INT TERM

cp "$INPUT" "$TMP"
# Write 0x7c (octal 174) at zero-based byte offset 455 (0x1c7).
printf '\174' | dd of="$TMP" bs=1 seek=455 conv=notrunc 2>/dev/null
chmod 0644 "$TMP"

OUT_SHA=$(sha256sum "$TMP" | cut -d' ' -f1)
if [ "$OUT_SHA" != "$EXPECTED_OUT" ]; then
    echo "error: internal check failed: patched SHA-256 is $OUT_SHA, expected $EXPECTED_OUT" >&2
    exit 1
fi

mv -f "$TMP" "$OUT"
trap - EXIT HUP INT TERM

echo "Wrote $OUT"
echo "  SHA-256: $OUT_SHA"
echo
echo "Legal note: this patched output is for local use with an NXP chipset only."
echo "It is not the unmodified linux-firmware image and must NOT be redistributed"
echo "standalone or committed to a public repository."
