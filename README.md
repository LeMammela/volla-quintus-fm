# LeTouch FM — Volla Phone Quintus (Ubuntu Touch 24.04.5 LTS)

> **Experimental Notice:** This is an experimental, AI-assisted proof-of-concept developed and tested on a real **Volla Phone Quintus (`algiz`)** running **Ubuntu Touch 24.04.5 LTS** (`arm64`, MediaTek MT6877 / MT6635, kernel `4.19.325+`). Use at your own risk; support is limited and no cross-device or upstream stability guarantee is provided.

> **Safety Warning:** **Never** run ALSA PCM capture (`arecord` / `parec` on `Hostless_FM`) or read `/proc/asound/.../status` while FM is active on this device. Doing so triggered two confirmed vendor kernel crashes (`Internal error: Oops` at `mtk_afe_pcm_pointer+0x64/0x100`). See [docs/TEST-RESULTS-AND-SAFETY.md](docs/TEST-RESULTS-AND-SAFETY.md).

## Core Problem & Technical Solution

Stock Ubuntu Touch `fm-radio-service` fails on Volla Phone Quintus for two independent reasons:

1. **Kernel `/dev/fm` LP64 ioctl ABI mismatch and missing `SEEK` handler:**
   - The vendor MediaTek kernel driver encodes pointer types inside `_IOWR` macro definitions. On `arm64` (LP64), this changes `FM_IOCTL_POWERUP` from `0xc006f500` to `0xc008f500` (16 of the 20 audited FM ioctl numbers differ), causing stock `POWERUP` calls to fail with `EPERM`.
   - `struct fm_tune_parm` includes an extra `deemphasis` byte (6 -> 8 bytes, moving `freq` from offset 4 to offset 6), and `struct rds_group_cnt` uses `uint32_t` counters instead of `unsigned long` (shrinking `RDSData_Struct` from 824 to 688 bytes on LP64).
   - The kernel dispatcher lacks a `FM_IOCTL_SEEK` handler.
   - **Solution:** [`patches/0001-quintus-ioctl-abi-and-search.patch`](patches/0001-quintus-ioctl-abi-and-search.patch) adds an opt-in CMake option (`-DQUINTUS_FM_ABI=ON`, default `OFF`) that fixes the LP64 `_IOWR` encodings and struct layouts, falls back to manual `TUNE`/`GETRSSI` scanning, synchronizes frequency after tuning, and cleans up failed initialization.

2. **Silent PulseAudio FM capture and safe hardware audio routing:**
   - Even after fixing `/dev/fm` control and RDS decoding, standard PulseAudio capture via `input-fm_tuner` outputs silence (zero samples). Probing ALSA PCM directly triggers vendor kernel Oops crashes in `mtk_afe_pcm_pointer`.
   - **Solution:** [`pulseaudio/module-letouch-fm.c`](pulseaudio/module-letouch-fm.c) is a PulseAudio 16.1 module that acquires the existing `droid.handle.v1` handle from `pulseaudio-modules-droid-30` and calls the Android Audio HAL 3.0 `create_audio_patch` API directly (`AUDIO_DEVICE_IN_FM_TUNER` -> `AUDIO_DEVICE_OUT_WIRED_HEADSET`). It sets the MT6877 FM headset gain index (`0..15`) via `set_audio_port_config`, exposes `/letouch/fm` message commands (`gain`, `renew`, `stop`), and enforces an 18-second watchdog lease.
   - [`patches/0002-direct-audio-and-rds-integration.patch`](patches/0002-direct-audio-and-rds-integration.patch) integrates `module-letouch-fm` control, 4-second lease renewal, wired-headset checks, and RDS `stationName`/`radioText` D-Bus metadata into `fm-radio-service`.
   - [`patches/0003-qtplugin-zero-argument-dbus.patch`](patches/0003-qtplugin-zero-argument-dbus.patch) fixes zero-argument D-Bus method calls (`asyncCallWithArgumentList(method, {})`) and null-tuner guards in the Qt Multimedia plugin (`src/qtplugin/radio_control.cpp`).

All three service patches target `ubports/development/core/fm-radio-service` commit `6df77ef5a58f024506d6c12f0c27674eefd5c3ae` (see [`patches/series`](patches/series)). For detailed technical notes and license inventory, see [docs/ARCHITECTURE-AND-ABI.md](docs/ARCHITECTURE-AND-ABI.md).

## Repository Layout

- `patches/` — Core `fm-radio-service` and Qt plugin patch series (`0001`, `0002`, `0003`).
- `pulseaudio/` — `module-letouch-fm.c`, pinned UBports package list (`audio-dependencies.tsv`), and cross-build script (`build-module.sh`).
- `scripts/` — Offline ABI verifier, container cross-builder, direct-route/D-Bus smoke tests, and non-destructive user-space install/uninstall scripts.
- `docs/` — ABI/architecture notes, hardware validation summary, and kernel crash safety documentation.
- `examples/lomiri-fm-app/` — Optional Lomiri/QML UI reference app.

## Quick Build & Test (Core Solution)

### 1. Offline LP64 ABI verification (no phone required)

Requires `g++` on an LP64 Linux host:

```bash
bash scripts/verify-abi.sh
```

Compiles and runs `scripts/abi-check/abi-check.cpp` in `/tmp` for both legacy (`QUINTUS_FM_ABI` off: `POWERUP=0xc006f500`, `Tune=6`, `RDS=824`) and Volla Quintus (`QUINTUS_FM_ABI` on: `POWERUP=0xc008f500`, `Tune=8`, `RDS=688`) profiles, verifying all `static_assert` size, offset, and ioctl checks.

### 2. Cross-build `fm-radio-service` and Qt plugin (`arm64`)

Runs inside a disposable `ubuntu:24.04` container (clones `fm-radio-service` at the pinned commit and applies `patches/series`):

```bash
docker run --rm -v "$PWD:/work" -w /work ubuntu:24.04 bash scripts/build-service-container.sh
```

Outputs `tmp/build-out/fm-radio-service` and `tmp/build-out/libqtmedia_fmradio.so` (ignored by Git). Pass `-e QUINTUS_FM_ABI=OFF` to check the default build.

### 3. Cross-build `module-letouch-fm.so` (`arm64`)

Fetch and SHA-256 verify the five pinned UBports PulseAudio 16.1 / droid-30 dev packages, then build the module inside `ubuntu:24.04`:

```bash
python3 scripts/fetch-audio-deps.py
docker run --rm -v "$PWD:/work" -w /work ubuntu:24.04 bash -c \
  'apt-get update -qq && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends gcc-aarch64-linux-gnu libc6-dev-arm64-cross libltdl-dev && sh pulseaudio/build-module.sh'
```

Outputs `tmp/build-out/module-letouch-fm.so`.

### 4. User-space install, test, and rollback (on phone as `phablet`)

With a **wired headset connected** and audio idle, copy `tmp/build-out/` to a staging directory on the phone (e.g., `~/fm-stage`):

```bash
# Install strictly under $HOME (does not overwrite stock /usr binaries, kernel, or firmware)
bash scripts/install-user.sh ~/fm-stage

# Optional: direct /dev/fm + HAL patch listening test (requires service stopped)
# FM_TEST_FREQ_100KHZ=893 FM_TEST_GAIN=8 python3 scripts/test-direct-route.py

# Exercise patched D-Bus service (start, volume, search, RDS, stop, disconnect cleanup)
FM_TEST_FREQ_KHZ=89300 python3 scripts/test-dbus-smoke.py

# Remove user-space installation and restore stock PulseAudio
bash scripts/uninstall-user.sh
```

Set `FM_SKIP_RDS=1` for `scripts/test-dbus-smoke.py` in weak-signal areas.

## Optional Lomiri / QML UI Reference

An optional QML frontend adapted from `mardy/fm-radio` (`ff23251d09e0590cd69656911b8d48df192f2b75`, GPLv3+) is included under [`examples/lomiri-fm-app/`](examples/lomiri-fm-app/) purely as a UI reference/example. It is **not** required for the core kernel ABI or PulseAudio routing solution. See [`examples/lomiri-fm-app/README.md`](examples/lomiri-fm-app/README.md) for details on the UI patch (`app-ui-rds-and-private-plugin.patch`) and CMake/Qbs build instructions.
