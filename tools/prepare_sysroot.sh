#!/usr/bin/env bash
# Prepare the CardputerZero cross-build sysroot with the libcamera an updated device has.
#
# The device SDK (BSP) ships libcamera 0.7. This downloads the SDK if it is missing and
# replaces its libcamera with the one from the Raspberry Pi archive; nothing else changes.
# To build for another release: LIBCAMERA_VERSION=<Debian version> tools/prepare_sysroot.sh
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
sysroot="${CM0_SDK_ROOT:-$root/.cache/sdk_bsp-src}"
downloads="$root/.cache/downloads"
sdk_url="${CM0_SDK_URL:-https://github.com/CardputerZero/M5CardputerZero-UserDemo/releases/download/v0.0.4/sdk_bsp.tar.gz}"
archive="${RPI_ARCHIVE:-http://archive.raspberrypi.com/debian}"
version="${LIBCAMERA_VERSION:-0.8.0+rpt20261104-1}"
upstream="${version%%+*}"        # 0.8.0
package="libcamera${upstream%.*}" # libcamera0.8

fetch() {
  local file="$downloads/${1##*/}"
  if [[ ! -f "$file" ]]; then
    echo "Downloading $1" >&2
    curl -fL --retry 3 -o "$file.part" "$1"
    mv "$file.part" "$file"
  fi
  printf '%s\n' "$file"
}

mkdir -p "$downloads" "$sysroot"
if [[ ! -d "$sysroot/usr/include" || ! -d "$sysroot/usr/lib" ]]; then
  sdk="$(fetch "$sdk_url")"
  tar -xzf "$sdk" -C "$sysroot"
fi

runtime="$(fetch "$archive/pool/main/libc/libcamera/${package}_${version}_arm64.deb")"
headers="$(fetch "$archive/pool/main/libc/libcamera/libcamera-dev_${version}_arm64.deb")"

# Remove the old copy first, so a build can never mix two versions.
libraries="$sysroot/usr/lib/aarch64-linux-gnu"
rm -f "$libraries"/libcamera.so* "$libraries"/libcamera-base.so*
rm -rf "$sysroot/usr/include/libcamera"
dpkg-deb -x "$runtime" "$sysroot"
dpkg-deb -x "$headers" "$sysroot"

if [[ ! -e "$libraries/libcamera.so" ]]; then
  echo "$libraries/libcamera.so is missing after unpacking $package" >&2
  exit 1
fi
echo "Sysroot ready with $package $version: $sysroot"
