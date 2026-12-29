#!/usr/bin/env bash
# Build the pinned Bruce Cardputer ADV firmware with the MattFlix Remote mode.
# Usage:
#   PIO_BIN=/path/to/pio ./build.sh             # integrated firmware
#   PIO_BIN=/path/to/pio ./build.sh --baseline  # same pins, no MattFlix mode
#
# Requirements: git, submodules access to GitHub, and PlatformIO running on
# Python 3.10 or newer (the Bruce platform 55.03.39 needs it).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BRUCE_REPO_URL="${BRUCE_REPO_URL:-https://github.com/BruceDevices/firmware.git}"
BRUCE_COMMIT="600ac2921f7b294a3337fc382dc0711e82d5de6f"
PATCH="$ROOT/patches/0001-bruce-mattflix-mode.patch"
WORK="${BRUCE_WORK_DIR:-$ROOT/.work/bruce}"
DIST="${BRUCE_DIST_DIR:-$ROOT/dist}"
PIO_BIN="${PIO_BIN:-pio}"
SLOT_BYTES=4128768 # ota_1 size, 0x3f0000

BASELINE=0
if [ "${1:-}" = "--baseline" ]; then
  BASELINE=1
elif [ -n "${1:-}" ]; then
  echo "Usage: $0 [--baseline]" >&2
  exit 2
fi

die() {
  echo "ERROR: $*" >&2
  exit 1
}

command -v git >/dev/null 2>&1 || die "git is not installed"
command -v "$PIO_BIN" >/dev/null 2>&1 || die "PlatformIO command not found: $PIO_BIN (set PIO_BIN)"
command -v python3 >/dev/null 2>&1 || die "python3 is not installed"
[ -f "$PATCH" ] || die "missing patch: $PATCH"
[ -f "$ROOT/partitions_dualboot_bruce.csv" ] || die "missing dual-boot partition table"

if [ ! -d "$WORK/.git" ]; then
  echo "Cloning Bruce $BRUCE_COMMIT into $WORK"
  mkdir -p "$WORK"
  git -C "$WORK" init -q
  git -C "$WORK" remote add origin "$BRUCE_REPO_URL" 2>/dev/null || \
    git -C "$WORK" remote set-url origin "$BRUCE_REPO_URL"
  git -C "$WORK" fetch --depth 1 origin "$BRUCE_COMMIT"
  git -C "$WORK" checkout -q --detach FETCH_HEAD
  git -C "$WORK" submodule update --init --recursive
else
  actual="$(git -C "$WORK" rev-parse HEAD)"
  [ "$actual" = "$BRUCE_COMMIT" ] || \
    die "$WORK is at $actual, expected $BRUCE_COMMIT. Use a new BRUCE_WORK_DIR."
  [ -z "$(git -C "$WORK" status --porcelain)" ] || \
    die "$WORK has local changes. Use a new BRUCE_WORK_DIR (for example BRUCE_WORK_DIR=/tmp/bruce-build-2)."
fi

# The patch includes the version pins, DIO/ota_1 build settings, build.py
# partition check fix, per-instance HID report map, and BLE-menu entry.
git -C "$WORK" apply --check "$PATCH"
if [ "$BASELINE" = 1 ]; then
  # Baseline keeps the build configuration, pins, and build.py fix only.
  git -C "$WORK" apply --exclude='lib/Bad_Usb_Lib/*' --exclude='src/core/menu_items/BleMenu.cpp' "$PATCH"
else
  git -C "$WORK" apply "$PATCH"
  mkdir -p "$WORK/src/modules/mattflix"
  cp "$ROOT/mattflix_mode.h" "$ROOT/mattflix_mode.cpp" "$WORK/src/modules/mattflix/"
fi
cp "$ROOT/partitions_dualboot_bruce.csv" "$WORK/"

mkdir -p "$DIST"
echo "Building in $WORK with $PIO_BIN"
(
  cd "$WORK"
  "$PIO_BIN" run -e m5stack-cardputer
) 2>&1 | tee "$DIST/build.log"

APP_BIN="$WORK/.pio/build/m5stack-cardputer/firmware.bin"
[ -f "$APP_BIN" ] || die "build did not produce $APP_BIN"
SIZE="$(wc -c < "$APP_BIN" | tr -d ' ')"
[ "$SIZE" -le "$SLOT_BYTES" ] || die "application image $SIZE bytes exceeds ota_1 slot $SLOT_BYTES bytes"

if [ "$BASELINE" = 1 ]; then
  NAME="bruce-baseline-600ac292.bin"
else
  NAME="mattflix-remote-bruce-600ac292.bin"
fi
cp "$APP_BIN" "$DIST/$NAME"
(
  cd "$DIST"
  shasum -a 256 "$NAME" > "$NAME.sha256"
)
echo "Application image: $DIST/$NAME"
echo "Size: $SIZE bytes; free in ota_1: $((SLOT_BYTES - SIZE)) bytes"
cat "$DIST/$NAME.sha256"
echo "Flash only this app-only image at 0x320000. Do not flash Bruce-m5stack-cardputer.bin or any merged/factory image."
