# Architecture, `/dev/fm` LP64 ABI, and Patch Tracks

This document details the technical root causes and fixes implemented for the Volla Phone Quintus (`algiz`, MediaTek MT6877 / FM chip MT6635) running Ubuntu Touch 24.04.5 LTS (`arm64`, kernel `4.19.325+`).

## 1. Kernel `/dev/fm` LP64 ABI (`patches/0001-quintus-ioctl-abi-and-search.patch`)

Base repository: `https://gitlab.com/ubports/development/core/fm-radio-service` at commit `6df77ef5a58f024506d6c12f0c27674eefd5c3ae`.

### `_IOWR` pointer-width encoding

The vendor kernel headers pass pointer types into selected `_IOWR(...)` macros. On LP64 (`arm64`), `sizeof(T *) == 8`, which changes the encoded request number even when the payload struct itself is smaller or larger than 8 bytes.

- In the 20-command used-code audit (`scripts/abi-check/abi-check.cpp`), **16 numeric request codes** change between legacy `fm-radio-service` and the Quintus driver (for example, `FM_IOCTL_POWERUP`: `0xc006f500` -> `0xc008f500`).
- `FM_IOCTL_SEEK` and `FM_IOCTL_DESENSE_CHECK` already matched LP64 pointer-encoded values; `FM_IOCTL_PRE_SEARCH` and `FM_IOCTL_RESTORE_SEARCH` remain 4-byte encodings.
- Unused commands (such as `FM_IOCTL_GETVOL`) were left unchanged.

### Struct layout changes

| Struct | Field / Change | Legacy LP64 | Quintus LP64 |
| --- | --- | --- | --- |
| `struct fm_tune_parm` | Adds `uint8_t deemphasis` before `freq` | `sizeof = 6`, `freq` offset `4` | `sizeof = 8`, `freq` offset `6` |
| `struct rds_group_cnt` (`RDSData_Struct.gc`) | Changes `unsigned long` counters to `uint32_t` | `RDSData_Struct = 824` bytes | `RDSData_Struct = 688` bytes |

All struct sizes, member offsets, and ioctl request values are statically asserted by `scripts/abi-check/abi-check.cpp` when compiled with `-DQUINTUS_FM_ABI`.

### Search fallback and initialization cleanup

- The recovered vendor kernel dispatcher (`fm_module.c`) contains no `FM_IOCTL_SEEK` case. Under `QUINTUS_FM_ABI`, `RadioControl::search()` calls `manualSearch()` directly using `TUNE` and `GETRSSI`, restores the starting frequency on wrap, and synchronizes the reported frequency after successful `COM_tune()`.
- Failed `open()` or `COM_pwr_up()` resets initialization state and closes the file descriptor on power-up failure. Note that these initialization fixes and zero-initialization corrections in `fmr/common.cpp` (`COM_seek`, `COM_active_af`) are active even when `QUINTUS_FM_ABI` is `OFF`.

## 2. Direct Audio HAL Routing & RDS (`patches/0002` + `pulseaudio/module-letouch-fm.c`)

Standard PulseAudio capture from `input-fm_tuner` returned silence (all zero samples) during testing. Instead of capturing PCM through ALSA, `pulseaudio/module-letouch-fm.c` routes FM audio directly inside the Android Audio HAL 3.0 layer:

1. **Shared HAL lookup:** Reads `"droid.handle.v1"` via `pa_shared_get()` from the loaded `pulseaudio-modules-droid-30` module (verifying API version >= `AUDIO_DEVICE_API_VERSION_3_0` and non-null `create_audio_patch`, `release_audio_patch`, and `set_audio_port_config`).
2. **Hardware audio patch:** Calls `create_audio_patch()` from `AUDIO_DEVICE_IN_FM_TUNER` to `AUDIO_DEVICE_OUT_WIRED_HEADSET` at 48 kHz, stereo, `AUDIO_FORMAT_PCM_16_BIT`.
3. **Gain control:** Calls `set_audio_port_config()` with `AUDIO_PORT_CONFIG_GAIN` and `AUDIO_GAIN_MODE_JOINT`, treating `gain.values[0]` as the MT6877 vendor FM volume table index `0..15` (volume percentage maps via `qRound(qBound(0, volume, 100) * 15.0 / 100.0)`; default 54% = index 8).
4. **Control protocol & watchdog lease:** Registers PulseAudio message handler `/letouch/fm` accepting:
   - `gain <0..15>` — update headset gain index and renew lease.
   - `renew` — verify `sink.primary_output` active port is `output-wired_headset` and `hal->state.mode == AUDIO_MODE_NORMAL`, then reset the expiry timer.
   - `stop` — schedule module unload and call `release_audio_patch()`.
   - If not renewed within **18 seconds** (the patched service renews every **4 seconds**), the module requests unload automatically.
5. **RDS metadata propagation:** `0002` also wires `metadata()` / `metadataChanged()` through `AbstractRadioControl -> Tuner -> TunerAdaptor`, decoding `PS_Data.PS[3]` (`stationName`, 8 bytes) and `RT_Data.TextData[3]` (`radioText`, 64 bytes) using Latin-1.

Note: In this historical implementation, `QUINTUS_FM_ABI` controls both the ioctl ABI fix and direct audio/RDS integration. Splitting them into independent build options remains future upstream design work.

## 3. Qt Multimedia Plugin (`patches/0003-qtplugin-zero-argument-dbus.patch`)

Independently applicable against `6df77ef5a58f024506d6c12f0c27674eefd5c3ae`. Modifies only `src/qtplugin/radio_control.cpp`:

- Changes `RadioControlPrivate::call()` to invoke `m_tuner->asyncCallWithArgumentList(method, {})` instead of passing default `QVariant` arguments to zero-argument D-Bus methods.
- Adds null-pointer guards on `m_tuner` in both `call()` and `setProperty()`.

## 4. Known Design Trade-offs & Upstream Notes

- `pulseaudio/module-letouch-fm.c` depends on private PulseAudio 16.1 and `pulseaudio-modules-droid-30` (`14.2.109`) headers/structs and hardcodes `pa__get_version()` to `"16.1"`.
- `fm-radio-service` invokes `/usr/bin/pactl` synchronously via `QProcess` (1.5 s timeout + 0.5 s kill wait) on the event loop.
- Wired-headset presence and `AUDIO_MODE_NORMAL` are checked via 4-second polling rather than event-driven unplug/call callbacks.
- RDS decoding uses Latin-1 rather than full EBU RDS character tables.
- This is an LP64-targeted option; 32-bit/compat ioctl behavior and other MediaTek devices are untested.

## 5. Licensing & Provenance Summary

This repository preserves original source notices and does not fabricate new license grants:

| Component | Existing Notice |
| --- | --- |
| `patches/0001`–`0003` (against `fm-radio-service`) | Core service/Qt files: LGPL-3; `fmr/fm.h` and `fmr/common.cpp`: Apache-2.0 (AOSP) |
| `scripts/abi-check/fm_typedef.h`, `kernel-fm_rds.h` | GPL-2.0 (MediaTek vendor kernel reference headers) |
| `pulseaudio/module-letouch-fm.c` and new helper scripts | No explicit license grant declared in the recovered standalone module/scripts; confirm authorship/licensing before redistribution or upstream submission |
| `examples/lomiri-fm-app/` | GPL-3.0-or-later (`mardy/fm-radio` @ `ff23251d09e0590cd69656911b8d48df192f2b75`) |
