#!/usr/bin/env python3
"""Exercise the patched com.lomiri.FMRadioService over D-Bus without touching PCM.

SAFETY WARNING:
Never run ALSA PCM capture (arecord / parec) or inspect /proc/asound/.../status
while FM is active on Volla Phone Quintus (known mtk_afe_pcm_pointer Oops).

Environment variables:
  FM_TEST_FREQ_KHZ  Target station frequency in kHz (default: 89300 = 89.3 MHz).
  FM_SKIP_RDS       Set to "1" to skip waiting for RDS stationName/radioText.
"""
import os
import pathlib
import subprocess
import time

import dbus

NAME = "com.lomiri.FMRadioService"
TUNER = NAME + ".Tuner"


def pactl(*arguments: str) -> str:
    return subprocess.check_output(["pactl", *arguments], text=True, timeout=4)


def boot_id() -> str:
    return pathlib.Path("/proc/sys/kernel/random/boot_id").read_text(encoding="utf-8")


def main() -> None:
    freq_khz = int(os.environ.get("FM_TEST_FREQ_KHZ", "89300"))
    skip_rds = os.environ.get("FM_SKIP_RDS", "0") == "1"

    bus = dbus.SessionBus(private=True)
    service = dbus.Interface(bus.get_object(NAME, "/com/lomiri/FMRadioService"), NAME)
    path = service.OpenTuner(timeout=8)
    tuner = dbus.Interface(bus.get_object(NAME, path), TUNER)
    props = dbus.Interface(bus.get_object(NAME, path), "org.freedesktop.DBus.Properties")

    def get(key: str):
        return props.Get(TUNER, key, timeout=4)

    def wait_for(key: str, condition, seconds: float = 5.0):
        end = time.monotonic() + seconds
        value = None
        while time.monotonic() < end:
            value = get(key)
            if condition(value):
                return value
            time.sleep(0.25)
        raise AssertionError(f"{key}: last value {value!r}")

    before = boot_id()
    daemon_pid = bus.get_object("org.freedesktop.DBus", "/org/freedesktop/DBus").GetConnectionUnixProcessID(
        NAME, dbus_interface="org.freedesktop.DBus"
    )
    exe_path = pathlib.Path(f"/proc/{daemon_pid}/exe").resolve()
    print(f"D-Bus service: {exe_path}")
    assert "letouch-fm" in str(exe_path), f"Unexpected service executable: {exe_path}"

    try:
        wait_for("AntennaConnected", bool)
        assert int(get("State")) == 0
        assert int(get("Volume")) == 54
        props.Set(TUNER, "Frequency", dbus.UInt32(freq_khz), timeout=4)
        tuner.Start(timeout=8)
        wait_for("State", lambda value: value == 1)
        assert int(get("Frequency")) == freq_khz
        assert "module-letouch-fm" in pactl("list", "short", "modules")
        print(f"Start: {freq_khz / 1000:.1f} MHz, active; direct headset route loaded")

        for value in (40, 54):
            props.Set(TUNER, "Volume", dbus.UInt32(value), timeout=4)
            assert int(get("Volume")) == value
        print("Volume: 40% -> 54%, UI property and HAL gain accepted")

        for direction, offset in (("SearchForward", -100), ("SearchBackward", 100)):
            props.Set(TUNER, "Frequency", dbus.UInt32(freq_khz + offset), timeout=4)
            getattr(tuner, direction)(timeout=8)
            wait_for("Searching", lambda value: not value, seconds=10)
            frequency = int(get("Frequency"))
            print(f"{direction}: stopped at {frequency / 1000:.1f} MHz")

        if skip_rds:
            print("RDS: skipped (FM_SKIP_RDS=1)")
        else:
            props.Set(TUNER, "Frequency", dbus.UInt32(freq_khz), timeout=4)
            metadata = wait_for("Metadata", lambda data: data.get("stationName"), seconds=25)
            print("RDS station:", metadata["stationName"])
            metadata = wait_for("Metadata", lambda data: data.get("radioText"), seconds=15)
            print("RDS text:", metadata["radioText"])
        assert "module-letouch-fm" in pactl("list", "short", "modules")
    finally:
        try:
            tuner.Stop(timeout=6)
            assert int(get("State")) == 0
            assert not get("Metadata")
            assert "module-letouch-fm" not in pactl("list", "short", "modules")
            print("Stop: route unloaded and RDS cleared")

            # Reopen once and verify D-Bus owner-disconnect cleanup releases the route.
            tuner.Start(timeout=8)
            wait_for("State", lambda value: value == 1)
            assert "module-letouch-fm" in pactl("list", "short", "modules")
        finally:
            bus.close()
            for _ in range(25):
                if "module-letouch-fm" not in pactl("list", "short", "modules"):
                    break
                time.sleep(0.2)
            else:
                raise AssertionError("D-Bus disconnect did not release the route")

    assert boot_id() == before, "Kernel boot ID changed during test!"
    print("Client disconnect: route unloaded; boot ID unchanged")


if __name__ == "__main__":
    main()
