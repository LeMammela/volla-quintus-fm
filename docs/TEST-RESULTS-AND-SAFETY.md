# Test Results, Kernel Crash Safety, and Limitations

All hardware observations were collected on **Volla Phone Quintus (`algiz`)**, MediaTek MT6877 / MT6635, **Ubuntu Touch 24.04.5 LTS (`arm64`)**, kernel `4.19.325+` (test date: 18 November 2026).

## Critical Safety Warning: Two Confirmed Vendor Kernel Crashes

**Do NOT run ALSA PCM capture (`arecord` / `parec` against `Hostless_FM`) or read `/proc/asound/.../status` while FM is active on Volla Phone Quintus.**

Two device reboots occurred during earlier diagnostic probes:

1. **Reboot #1 (`arecord` / `Hostless_FM` capture):**
   - `ramoops` console log recorded `Internal error: Oops` at `pc : mtk_afe_pcm_pointer+0x64/0x100` with stack path through `__snd_pcm_lib_xfer` / `snd_pcm_common_ioctl`.
2. **Reboot #2 (`/proc/asound/.../status` read while direct HAL route was active):**
   - `ramoops` console log recorded the same faulting instruction `mtk_afe_pcm_pointer+0x64/0x100` with `snd_pcm_status` / `snd_pcm_substream_proc_stat` in the trace.

Both triggers point to a vendor PCM pointer fault in the kernel AFE driver. All later direct-route tests (`scripts/test-direct-route.py`, `scripts/test-dbus-smoke.py`) strictly avoid PCM capture and `/proc/asound/.../status` reads. Avoiding these triggers prevented reboots during subsequent tests, though it does not fix the underlying vendor kernel defect.

## Hardware Validation Summary

| Test / Observation | Result |
| --- | --- |
| Stock `FM_IOCTL_POWERUP` (`0xc006f500`) | Fails with `EPERM`; `RDS_OFF` and `POWERDOWN` also fail |
| Patched ABI (`QUINTUS_FM_ABI=ON`) ioctls | Power up/down, hardware info, tune, mute, RDS enable, volume, and RSSI return `0` |
| Broadcast reception & RDS (89.3 MHz) | Received `P1 SR`, PI `e201`, radiotext `"Ekot 16:45"` (approx. -50 to -55 dBm) |
| Manual `TUNE`/`GETRSSI` search | Works in both directions; weak selectivity can stop adjacent to a strong station (e.g., 89.4 next to 89.3 MHz) |
| Standard PulseAudio `input-fm_tuner` capture | 4 runs, 48,000 zero samples each (silent) |
| Direct HAL patch at gain index 3 | Route created, no audible sound reported |
| Direct HAL patch at gain index 8 (54%) | **User-confirmed audible FM radio** in wired headset |
| Integrated `fm-radio-service` + `module-letouch-fm` | Route load/release, gain change (8 -> 6 -> 8), `Stop` unload, and D-Bus disconnect auto-unload all passed with stock-file checksums and `boot_id` unchanged |
| Private Qt plugin + optional Lomiri UI | Plugin loaded; start, tune, search both directions, RDS (`USApodden`), volume, and stop succeeded via signal-driven Qt test |

## Offline Verification (No Phone Required)

- `bash scripts/verify-abi.sh` compiles and passes all LP64 compile-time `static_assert` checks against the recovered MediaTek kernel declarations (`Tune=6 RDS=824` legacy vs `Tune=8 RDS=688` Quintus).
- `patches/0001`–`0003` apply cleanly and reverse cleanly to `fm-radio-service` commit `6df77ef5a58f024506d6c12f0c27674eefd5c3ae`.
- `examples/lomiri-fm-app/app-ui-rds-and-private-plugin.patch` applies and reverses cleanly to `mardy/fm-radio` commit `ff23251d09e0590cd69656911b8d48df192f2b75`.

## Known Limitations

- Tested on a single device, OS release, kernel (`4.19.325+`), and vendor image; exact vendor kernel commit ID was not pinned.
- Manual search steps by 0.1 MHz and may time out across wide bands or lock onto adjacent sidebands of strong transmitters.
- `FM_IOCTL_SOFT_MUTE_TUNE` returned invalid for seven tested frequencies (including an RDS-verified station) and is not used.
- Incoming/outgoing phone calls, headset unplug during active playback, suspend/resume, Bluetooth/speaker routing, concurrent media streams, long sessions, and repeated HAL error recovery have not been comprehensively tested.
- Touch-event injection (`uinput`) did not reach the Lomiri window in automated UI tests; GUI verification relied on Qt button signals.
- Independent build switches separating ABI, direct audio routing, and RDS metadata are not yet implemented.
