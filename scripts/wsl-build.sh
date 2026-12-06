#!/bin/bash
# Sets up a WSL Ubuntu distro and builds the sd card image.
#
# Run from PowerShell in the root of your Windows clone of this repository:
#   wsl -d Ubuntu-24.04 -u root -- bash scripts/wsl-build.sh rpi02w
#
# It builds the commit checked out in the Windows clone (uncommitted changes
# are not included) in a separate Linux clone, and copies the image to the
# images/ folder of the Windows clone as aawg-<board>-sdcard.img.
#
# Boards: rpi0w, rpi02w, rpi3a, rpi4, rpi5 (default rpi02w).
# Add "clean" after the board to rebuild everything, needed after changes to the
# defconfigs or the kernel config, which an incremental build does not pick up:
#   wsl -d Ubuntu-24.04 -u root -- bash scripts/wsl-build.sh rpi02w clean
# Set AAWG_BUILD_DIR to change where the Linux clone is kept.
set -eo pipefail

BOARD=${1:-rpi02w}
CLEAN=${2:-}
if [ -n "$CLEAN" ] && [ "$CLEAN" != clean ]; then
  echo "Unknown option '$CLEAN'. Use 'clean' to rebuild everything." >&2; exit 1
fi
case "$BOARD" in
  rpi0w)  DEFCONFIG=raspberrypi0w_defconfig ;;
  rpi02w) DEFCONFIG=raspberrypizero2w_defconfig ;;
  rpi3a)  DEFCONFIG=raspberrypi3a_defconfig ;;
  rpi4)   DEFCONFIG=raspberrypi4_defconfig ;;
  rpi5)   DEFCONFIG=raspberrypi5_defconfig ;;
  *) echo "Unknown board '$BOARD'. Use rpi0w, rpi02w, rpi3a, rpi4 or rpi5." >&2; exit 1 ;;
esac

SRC=$(cd "$(dirname "$0")/.." && pwd)
WORK=${AAWG_BUILD_DIR:-/opt/aawg/WirelessAndroidAutoDongle}
OUT=$WORK/buildroot/output/$BOARD
step() { echo; echo "==> $*"; }

if [ "$(id -u)" != 0 ]; then
  echo "Run this as root: wsl -d <distro> -u root -- bash scripts/wsl-build.sh $BOARD" >&2; exit 1
fi

# Buildroot refuses to build when PATH contains spaces, which the Windows
# PATH that WSL adds does.
export PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin

step "Checking the build dependencies"
PACKAGES="build-essential git wget cpio unzip rsync bc file python3 libncurses-dev perl patch gzip bzip2 tar xz-utils ca-certificates"
MISSING=$(for p in $PACKAGES; do dpkg -s "$p" > /dev/null 2>&1 || echo "$p"; done)
if [ -n "$MISSING" ]; then
  echo "Installing:" $MISSING
  apt-get -q update
  DEBIAN_FRONTEND=noninteractive apt-get -q install -y $MISSING
fi

# WSL keeps the clock in sync with Windows. Ubuntu's own time sync fights it
# and makes the clock jump, which breaks configure scripts with "newly
# created file is older than distributed files".
if command -v systemctl > /dev/null && systemctl is-enabled systemd-timesyncd > /dev/null 2>&1; then
  step "Disabling systemd-timesyncd, WSL syncs the clock with Windows"
  systemctl disable --now systemd-timesyncd
fi

if ! getent hosts github.com > /dev/null; then
  echo "Cannot resolve github.com, DNS is not working in WSL. See 'Troubleshooting WSL builds' in BUILDING.md." >&2
  exit 1
fi

# The Windows clone is owned by a different user, git would refuse to read it.
srcgit() { git -c safe.directory='*' -C "$SRC" "$@"; }
COMMIT=$(srcgit rev-parse HEAD)
step "Building $(srcgit log -1 --format='%h %s') for $BOARD"
# Ignore line ending differences: Windows git checks files out with CRLF, this git does not know about that.
if ! srcgit diff HEAD --quiet --ignore-cr-at-eol -- . ':!buildroot'; then
  echo "Note: the Windows clone has uncommitted changes. They are not included in this build."
fi

step "Updating the Linux clone in $WORK"
if [ ! -d "$WORK/.git" ]; then
  mkdir -p "$(dirname "$WORK")"
  git init -q "$WORK"
fi
git -C "$WORK" fetch -q --upload-pack="git -c safe.directory='*' upload-pack" "$SRC" HEAD
git -C "$WORK" checkout -q --force --detach FETCH_HEAD
git -C "$WORK" submodule update --init --recursive

if [ -n "$CLEAN" ] && [ -d "$OUT" ]; then
  # Keeps the downloaded sources in buildroot/dl, only the build output is removed
  step "Removing the previous build output in $OUT"
  rm -rf "$OUT"
fi

step "Configuring with $DEFCONFIG"
make -C "$WORK/buildroot" -s BR2_EXTERNAL="$WORK/aa_wireless_dongle" O="$OUT" "$DEFCONFIG"

step "Building, log in $OUT/build.log"
START=$(date +%s)
# Buildroot only copies the source of a local package (the aawgd daemon) again on a rebuild,
# a plain make would keep using the old copy after a code change.
build() {
  if ls -d "$OUT"/build/aawg-* > /dev/null 2>&1; then
    make -C "$OUT" aawg-rebuild || return 1
  fi
  make -C "$OUT"
}
if ! build 2>&1 | tee "$OUT/build.log"; then
  echo; echo "BUILD FAILED after $(( ($(date +%s) - START) / 60 )) min. See $OUT/build.log." >&2
  echo "Run the same command again to continue where it stopped." >&2
  exit 1
fi

mkdir -p "$SRC/images"
cp "$OUT/images/sdcard.img" "$SRC/images/aawg-$BOARD-sdcard.img"
echo; echo "BUILD OK in $(( ($(date +%s) - START) / 60 )) min: images/aawg-$BOARD-sdcard.img"
