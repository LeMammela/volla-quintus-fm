# Optional Lomiri / QML FM Radio UI (Reference Example)

This directory contains an **optional** Qt/QML frontend included solely as a UI reference/example. It is not required to use or test the core Volla Phone Quintus `/dev/fm` kernel ABI patches or the `module-letouch-fm` PulseAudio direct-routing module.

## Upstream & License

Adapted from [`mardy/fm-radio`](https://gitlab.com/mardy/fm-radio) at commit `ff23251d09e0590cd69656911b8d48df192f2b75` under the GNU General Public License v3 or later (`GPL-3.0-or-later`).

## Included Changes (`app-ui-rds-and-private-plugin.patch`)

The source tree here already has [`app-ui-rds-and-private-plugin.patch`](app-ui-rds-and-private-plugin.patch) applied:

- Displays and parses frequencies in **MHz** (87.5–108.0 MHz, decimal comma or dot) instead of kHz.
- Connects to `org.freedesktop.DBus.Properties.PropertiesChanged` on `com.lomiri.FMRadioService.Tuner` to expose RDS `stationName` and `radioText` to QML via `fmRds`.
- Displays wired-headset and tuner error messages and disables previous/next buttons while stopped or searching.
- Adds `<app-dir>/plugins` to `QCoreApplication::libraryPaths()` so the app can load a private `plugins/mediaservice/libqtmedia_fmradio.so` (patched by `patches/0003-qtplugin-zero-argument-dbus.patch`) without replacing the system plugin.

## Building

A `CMakeLists.txt` is provided for cross-building inside an Ubuntu 24.04 (`arm64`) container with `qtbase5-dev:arm64`, `qtmultimedia5-dev:arm64`, `qtdeclarative5-dev:arm64`, and `qtdeclarative5-dev-tools:amd64`:

```bash
cmake -S examples/lomiri-fm-app -B /tmp/app-build \
  -DCMAKE_TOOLCHAIN_FILE=/tmp/arm64.cmake \
  -DCMAKE_BUILD_TYPE=Release
cmake --build /tmp/app-build -j "$(nproc)"
```

Upstream Qbs / Clickable metadata (`fm-radio.qbs`, `clickable.yaml`, `qbs/`) is also retained.

To install alongside the core service, copy `fmradio`, `data/fmradio.svg`, and `tmp/build-out/libqtmedia_fmradio.so` into the staging directory passed to `scripts/install-user.sh`.
