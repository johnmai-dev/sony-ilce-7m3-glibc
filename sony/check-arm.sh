#!/bin/sh
# Run against a staged ARM EABI installation, never the host libc.
set -eu
stage=${1:?usage: check-arm.sh /absolute/path/to/staged-sysroot}
case "$stage" in /*) ;; *) echo 'Expected an absolute path' >&2; exit 2;; esac
here=$(CDPATH='' cd "$(dirname "$0")" && pwd)
cc=${ARM_CC:-arm-linux-gnueabi-gcc-12}
headers=${ARM_HEADERS:-/usr/arm-linux-gnueabi/include}
tmp=$(mktemp -d)
trap 'rm -r "$tmp"' EXIT
test -f "$stage/lib/ld-linux.so.3"
test -f "$stage/lib/libc.so.6"
for bits in 32 64; do
  "$cc" --sysroot="$stage" -B"$stage/usr/lib/" -L"$stage/usr/lib" \
    -isystem "$stage/usr/include" -idirafter "$headers" \
    -march=armv7-a -mfpu=vfpv3-d16 -mfloat-abi=softfp -O2 -Wall -Werror \
    -D_FILE_OFFSET_BITS=64 -D_TIME_BITS="$bits" -pthread \
    "$here/test-reltime.c" -o "$tmp/wait-$bits"
  timeout 20 qemu-arm -L "$stage" "$stage/lib/ld-linux.so.3" \
    --library-path "$stage/lib:$stage/usr/lib" "$tmp/wait-$bits"
done
