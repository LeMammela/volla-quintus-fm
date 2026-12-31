#!/usr/bin/env python3
"""Directly test /dev/fm LP64 ioctls and module-letouch-fm wired-headset routing.

SAFETY WARNING:
Never run ALSA PCM capture (arecord / parec on Hostless_FM) or read
/proc/asound/.../status while FM is active on Volla Phone Quintus. Doing so
triggered two confirmed vendor kernel crashes (Internal error: Oops at
mtk_afe_pcm_pointer+0x64/0x100). This script verifies only the direct
Android Audio HAL patch route and requires human listening via wired headset.

Environment variables:
  FM_TEST_FREQ_100KHZ  Target frequency in 100 kHz units (default: 893 = 89.3 MHz).
  FM_TEST_GAIN         MT6877 FM headset gain index 0..15 (default: 8).
"""
import fcntl
import os
import re
import struct
import subprocess
import time

FM_IOCTL_POWERUP = 0xC008F500
FM_IOCTL_POWERDOWN = 0xC008F501
FM_IOCTL_SETVOL = 0xC008F504
FM_IOCTL_MUTE = 0xC008F506
FM_IOCTL_GETRSSI = 0xC008F507


def pactl(*args: str) -> str:
    return subprocess.check_output(["pactl", *args], text=True, timeout=6).strip()


def do_ioctl(fd: int, request: int, fmt: str, *values: int) -> tuple:
    data = bytearray(struct.pack(fmt, *values))
    fcntl.ioctl(fd, request, data)
    return struct.unpack(fmt, data)


def ensure_wired_headset() -> str:
    for sink in re.split(r"(?m)^Sink #", pactl("list", "sinks")):
        if "Name: sink.primary_output" not in sink:
            continue
        match = re.search(r"Active Port: (output-wired_headset)\s*$", sink, re.M)
        if match:
            return match.group(1)
    raise RuntimeError("output-wired_headset is not active on sink.primary_output")


def main() -> None:
    freq_100khz = int(os.environ.get("FM_TEST_FREQ_100KHZ", "893"))
    gain = int(os.environ.get("FM_TEST_GAIN", "8"))
    if not (875 <= freq_100khz <= 1080):
        raise SystemExit(f"FM_TEST_FREQ_100KHZ out of band (875..1080): {freq_100khz}")
    if not (0 <= gain <= 15):
        raise SystemExit(f"FM_TEST_GAIN out of range (0..15): {gain}")

    if pactl("list", "short", "source-outputs"):
        raise RuntimeError("Existing audio recording is active; aborting.")
    if "Corked: no" in pactl("list", "sink-inputs"):
        raise RuntimeError("Existing audio playback is active; aborting.")

    port = ensure_wired_headset()
    print(f"Headset port: {port}, sink mute: {pactl('get-sink-mute', 'sink.primary_output')}", flush=True)
    print(f"Tuning to {freq_100khz / 10:.1f} MHz with gain index {gain}", flush=True)

    fd = os.open("/dev/fm", os.O_RDWR)
    powered = False
    module_index = None

    try:
        # struct fm_tune_parm: err, band, space, hilo, deemphasis, padding, freq
        tune = do_ioctl(fd, FM_IOCTL_POWERUP, "<5BxH", 0, 1, 1, 0, 0, freq_100khz)
        powered = True
        print("POWERUP:", tune, flush=True)
        do_ioctl(fd, FM_IOCTL_SETVOL, "<I", gain)
        do_ioctl(fd, FM_IOCTL_MUTE, "<I", 0)
        rssi_before = do_ioctl(fd, FM_IOCTL_GETRSSI, "<i", 0)[0]
        print(f"RSSI before route: {rssi_before} dBm", flush=True)

        module_index = pactl("load-module", "module-letouch-fm", "activate=yes", f"gain={gain}")
        print(f"Loaded module-letouch-fm (index {module_index}); listen for 12 seconds ...", flush=True)
        time.sleep(12)

        rssi_during = do_ioctl(fd, FM_IOCTL_GETRSSI, "<i", 0)[0]
        print(f"RSSI during route: {rssi_during} dBm", flush=True)
    finally:
        try:
            if module_index is not None:
                pactl("unload-module", module_index)
                print("Unloaded module-letouch-fm", flush=True)
        finally:
            try:
                if powered:
                    print("POWERDOWN:", do_ioctl(fd, FM_IOCTL_POWERDOWN, "<i", 0), flush=True)
            finally:
                os.close(fd)


if __name__ == "__main__":
    main()
