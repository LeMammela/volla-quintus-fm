#!/bin/bash
# Non-destructive user-space installer for Volla Phone Quintus (Ubuntu Touch 24.04.5 LTS).
#
# Installs everything under $HOME without modifying stock /usr binaries, kernel,
# or firmware. Automatically rolls back on failure.
#
# Usage:
#   bash scripts/install-user.sh <stage-dir>
#
# Required files in <stage-dir>:
#   - fm-radio-service
#   - module-letouch-fm.so
#
# Optional files in <stage-dir> (for the optional Lomiri/QML UI):
#   - fmradio
#   - fmradio.svg (optional icon)
#   - libqtmedia_fmradio.so (installed as a private Qt mediaservice plugin)
set -euo pipefail

if [ $# -ne 1 ]; then
    echo "Usage: $0 <stage-dir>" >&2
    exit 1
fi

stage="$1"
app="$HOME/.local/opt/letouch-fm"
entry="$HOME/.local/share/applications/letouch-fm.desktop"
unit="$HOME/.config/systemd/user/letouch-fm-radio.service"
pulse_dropin="$HOME/.config/systemd/user/pulseaudio.service.d/80-letouch-fm.conf"
modpath=/usr/lib/pulse-16.1+dfsg1/modules
boot="$(cat /proc/sys/kernel/random/boot_id)"
started="$(date -Is)"
rollback=yes

for required in fm-radio-service module-letouch-fm.so; do
    if [ ! -f "$stage/$required" ]; then
        echo "Missing required file in staging directory: $stage/$required" >&2
        exit 1
    fi
done

for target in "$app" "$entry" "$unit" "$pulse_dropin"; do
    if [[ -e "$target" || -L "$target" ]]; then
        echo "Installation location already exists: $target" >&2
        echo "Run scripts/uninstall-user.sh first if you want to reinstall." >&2
        exit 1
    fi
done

sink_inputs="$(timeout 5 pactl list sink-inputs)"
if grep -q 'Corked: no' <<< "$sink_inputs" || [[ -n $(timeout 5 pactl list short source-outputs) ]]; then
    echo "Audio is currently in use. Stop playback/recording before installing." >&2
    exit 1
fi
if pgrep -x fm-radio-servic >/dev/null; then
    echo "An FM radio service is already running." >&2
    exit 1
fi

baseline="$(sha256sum \
    /usr/bin/fm-radio-service \
    /usr/share/dbus-1/services/com.lomiri.FMRadioService.service \
    /usr/lib/aarch64-linux-gnu/qt5/plugins/mediaservice/libqtmedia_fmradio.so)"

cleanup() {
    local result=$?
    trap - EXIT
    if [[ $rollback == yes ]]; then
        echo "Rolling back user-space installation ..." >&2
        timeout 5 pactl send-message /letouch/fm stop null >/dev/null 2>&1 || :
        timeout 8 systemctl --user stop letouch-fm-radio.service >/dev/null 2>&1 || :
        rm -f -- "$entry" "$unit" "$pulse_dropin"
        timeout 10 systemctl --user daemon-reload >/dev/null 2>&1 || :
        timeout 18 systemctl --user restart pulseaudio.service >/dev/null 2>&1 || :
        rm -rf -- "$app"
    fi
    journalctl --user -u pulseaudio.service --since "$started" --no-pager |
        grep -Ei 'LeTouch FM|module-letouch-fm|Watchdog|segfault' || :
    [[ $(cat /proc/sys/kernel/random/boot_id) == "$boot" ]] || result=1
    sha256sum -c <<< "$baseline" || result=1
    exit "$result"
}
trap cleanup EXIT
trap 'exit 130' INT TERM HUP

install -d -- "$app/modules" "$(dirname "$unit")" "$(dirname "$pulse_dropin")"
install -m 755 -- "$stage/fm-radio-service" "$app/"
install -m 644 -- "$stage/module-letouch-fm.so" "$app/modules/"

if ldd "$app/fm-radio-service" | grep -q 'not found'; then
    echo "Missing runtime libraries for fm-radio-service" >&2
    exit 1
fi

cat > "$unit" <<EOF
[Unit]
Description=LeTouch FM radio service

[Service]
Type=dbus
BusName=com.lomiri.FMRadioService
ExecStart=$app/fm-radio-service
TimeoutStartSec=6
TimeoutStopSec=8
EOF

cat > "$pulse_dropin" <<EOF
[Service]
Environment=PULSE_DLPATH=$app/modules:$modpath
EOF

timeout 10 systemctl --user daemon-reload
timeout 18 systemctl --user restart pulseaudio.service

dry_index="$(timeout 5 pactl load-module module-letouch-fm activate=no)"
timeout 5 pactl unload-module "$dry_index"
echo "PulseAudio module dry-load succeeded (index $dry_index unloaded)."

timeout 8 systemctl --user start letouch-fm-radio.service

if [ -f "$stage/fmradio" ]; then
    install -d -- "$(dirname "$entry")"
    install -m 755 -- "$stage/fmradio" "$app/"
    if ldd "$app/fmradio" | grep -q 'not found'; then
        echo "Missing runtime libraries for fmradio" >&2
        exit 1
    fi
    if [ -f "$stage/libqtmedia_fmradio.so" ]; then
        install -d -- "$app/plugins/mediaservice"
        install -m 755 -- "$stage/libqtmedia_fmradio.so" "$app/plugins/mediaservice/"
    fi
    icon_line=""
    if [ -f "$stage/fmradio.svg" ]; then
        install -m 644 -- "$stage/fmradio.svg" "$app/"
        icon_line="Icon=$app/fmradio.svg"
    fi
    cat > "$app/launch" <<'EOF'
#!/bin/sh
set -e
systemctl --user start letouch-fm-radio.service
exec "$HOME/.local/opt/letouch-fm/fmradio" "$@"
EOF
    chmod 755 "$app/launch"
    cat > "$entry" <<EOF
[Desktop Entry]
Version=1.0
Name=FM radio
Comment=Listen to FM radio on Volla Phone Quintus
Type=Application
Exec=$app/launch
$icon_line
Categories=AudioVideo;Audio;
Terminal=false
X-Ubuntu-Touch=true
EOF
    echo "Installed optional Lomiri UI launcher: $entry"
fi

rollback=no
echo "Installed core FM service and PulseAudio module under $app"
echo "Next step (with wired headset connected): python3 scripts/test-dbus-smoke.py"
