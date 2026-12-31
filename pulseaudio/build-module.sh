#!/bin/sh
# Cross-compile module-letouch-fm.so for arm64 against the pinned UBports
# PulseAudio 16.1 / pulseaudio-modules-droid-30 sysroot.
# Run scripts/fetch-audio-deps.py first to populate tmp/fm-audio-deps/sysroot.
set -eu

REPO_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SYSROOT_USR="${SYSROOT_USR:-$REPO_ROOT/tmp/fm-audio-deps/sysroot/usr}"
OUT_DIR="${OUT_DIR:-$REPO_ROOT/tmp/build-out}"

if [ ! -f "$SYSROOT_USR/include/droid/droid-util.h" ] && \
   [ ! -f "$SYSROOT_USR/include/pulsecore/modules/droid-30/droid/droid-util.h" ]; then
    echo "Error: droid-util.h not found under $SYSROOT_USR." >&2
    echo "Run 'python3 scripts/fetch-audio-deps.py' first to download and extract the audio dependencies." >&2
    exit 1
fi

mkdir -p "$OUT_DIR"

aarch64-linux-gnu-gcc -std=gnu11 -O2 -Wall -Wextra -Werror -fPIC -shared \
    -D_GNU_SOURCE -D__INCLUDED_FROM_PULSE_AUDIO '-DPACKAGE="pulseaudio"' \
    -DHAVE_ATOMIC_BUILTINS -DHAVE_ATOMIC_BUILTINS_MEMORY_MODEL \
    -isystem "$SYSROOT_USR/include" \
    -isystem "$SYSROOT_USR/include/android-30" \
    -isystem "$SYSROOT_USR/include/pulsecore/modules/droid-30" \
    -Wl,-z,relro,-z,now \
    -Wl,-rpath,/usr/lib/pulse-16.1+dfsg1/modules \
    -L"$SYSROOT_USR/lib/pulse-16.1+dfsg1/modules" \
    "$REPO_ROOT/pulseaudio/module-letouch-fm.c" \
    -l:libdroid-util-30.so \
    -o /tmp/module-letouch-fm.so

install -o "$(stat -c %u "$REPO_ROOT")" -g "$(stat -c %g "$REPO_ROOT")" -m 644 \
    /tmp/module-letouch-fm.so "$OUT_DIR/module-letouch-fm.so"
rm -f /tmp/module-letouch-fm.so
echo "Built $OUT_DIR/module-letouch-fm.so"
