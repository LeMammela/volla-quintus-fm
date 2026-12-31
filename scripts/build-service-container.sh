#!/bin/bash
# Cross-build fm-radio-service and libqtmedia_fmradio.so for arm64 inside a
# disposable Ubuntu 24.04 (noble) container.
#
# Do NOT run directly on your host or phone: this script modifies apt sources.
# Usage from repository root:
#   docker run --rm -v "$PWD:/work" -w /work ubuntu:24.04 bash scripts/build-service-container.sh
#
# Set QUINTUS_FM_ABI=OFF in the container environment to verify the default build.
set -euo pipefail

export DEBIAN_FRONTEND=noninteractive
WORK_DIR="${WORK_DIR:-/work}"
OUT_DIR="$WORK_DIR/tmp/build-out"
SERVICE_REPO="https://gitlab.com/ubports/development/core/fm-radio-service.git"
SERVICE_COMMIT="6df77ef5a58f024506d6c12f0c27674eefd5c3ae"

dpkg --add-architecture arm64
sed -i "/^Types:/a Architectures: amd64" /etc/apt/sources.list.d/ubuntu.sources
cat > /etc/apt/sources.list.d/arm64.list <<'LIST'
deb [arch=arm64] http://ports.ubuntu.com/ubuntu-ports noble main universe
deb [arch=arm64] http://ports.ubuntu.com/ubuntu-ports noble-updates main universe
deb [arch=arm64] http://ports.ubuntu.com/ubuntu-ports noble-security main universe
LIST

apt-get -o Acquire::Retries=2 update -qq
apt-get install -y -qq --no-install-recommends \
    ca-certificates git cmake make pkg-config g++-aarch64-linux-gnu \
    qtbase5-dev-tools:amd64 qt5-qmake:amd64 python3:amd64 \
    > /tmp/install.log 2>&1 || { tail -45 /tmp/install.log; exit 1; }

mkdir -p /tmp/arm-debs/partial /tmp/arm-files
apt-get -o Dir::Cache::archives=/tmp/arm-debs -y -qq --download-only install \
    --no-install-recommends qtbase5-dev:arm64 qtmultimedia5-dev:arm64 libpulse-dev:arm64 \
    > /tmp/download.log 2>&1 || { tail -45 /tmp/download.log; exit 1; }

for package in /tmp/arm-debs/*_arm64.deb; do
    dpkg-deb -x "$package" /tmp/arm-files
done
cp -a /tmp/arm-files/usr/lib/aarch64-linux-gnu /usr/lib/
cp -a /tmp/arm-files/usr/include/. /usr/include/
if [ -d /tmp/arm-files/lib/aarch64-linux-gnu ]; then
    cp -a /tmp/arm-files/lib/aarch64-linux-gnu /usr/lib/
fi

mkdir -p /usr/lib/aarch64-linux-gnu/qt5/bin
for tool in qmake moc rcc uic; do
    ln -sf "/usr/lib/qt5/bin/$tool" "/usr/lib/aarch64-linux-gnu/qt5/bin/$tool"
done

cat > /tmp/arm64.cmake <<'CMAKE'
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)
set(CMAKE_C_COMPILER aarch64-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER aarch64-linux-gnu-g++)
set(CMAKE_PREFIX_PATH /usr/lib/aarch64-linux-gnu/cmake)
set(CMAKE_EXE_LINKER_FLAGS_INIT "-Wl,-rpath-link,/usr/lib/aarch64-linux-gnu")
CMAKE

rm -rf /tmp/fm-radio-service-src
if [ -d "$WORK_DIR/tmp/fm-radio-service" ]; then
    echo "Using existing source tree at $WORK_DIR/tmp/fm-radio-service"
    cp -a "$WORK_DIR/tmp/fm-radio-service" /tmp/fm-radio-service-src
else
    echo "Cloning fm-radio-service at $SERVICE_COMMIT and applying patches/series ..."
    git clone "$SERVICE_REPO" /tmp/fm-radio-service-src
    git -C /tmp/fm-radio-service-src checkout --detach "$SERVICE_COMMIT"
    while IFS= read -r patch; do
        [ -n "$patch" ] || continue
        git -C /tmp/fm-radio-service-src apply "$WORK_DIR/patches/$patch"
        echo "Applied patches/$patch"
    done < "$WORK_DIR/patches/series"
fi

export PKG_CONFIG_LIBDIR=/usr/lib/aarch64-linux-gnu/pkgconfig:/usr/share/pkgconfig
abi="${QUINTUS_FM_ABI:-ON}"

cmake -S /tmp/fm-radio-service-src -B /tmp/build \
    -DCMAKE_TOOLCHAIN_FILE=/tmp/arm64.cmake \
    -DCMAKE_BUILD_TYPE=Release \
    -DENABLE_TESTS=OFF \
    -DQUINTUS_FM_ABI="$abi"
cmake --build /tmp/build --target fm-radio-service qtmedia_fmradio -j "$(nproc)"

mkdir -p "$OUT_DIR"
owner_uid="$(stat -c '%u' "$WORK_DIR")"
owner_gid="$(stat -c '%g' "$WORK_DIR")"
install -o "$owner_uid" -g "$owner_gid" -m 755 \
    /tmp/build/src/service/fm-radio-service "$OUT_DIR/fm-radio-service"
install -o "$owner_uid" -g "$owner_gid" -m 755 \
    /tmp/build/src/qtplugin/libqtmedia_fmradio.so "$OUT_DIR/libqtmedia_fmradio.so"

echo "Built $OUT_DIR/fm-radio-service and $OUT_DIR/libqtmedia_fmradio.so (QUINTUS_FM_ABI=$abi)"
