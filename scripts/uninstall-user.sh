#!/bin/bash
# Remove the user-space LeTouch FM installation and restore stock PulseAudio.
# Run as the phablet user on Volla Phone Quintus with audio idle.
# Restarts pulseaudio.service, which briefly interrupts active audio streams.
set -euo pipefail

app="$HOME/.local/opt/letouch-fm"
entry="$HOME/.local/share/applications/letouch-fm.desktop"
unit="$HOME/.config/systemd/user/letouch-fm-radio.service"
pulse_dropin="$HOME/.config/systemd/user/pulseaudio.service.d/80-letouch-fm.conf"

timeout 5 pactl send-message /letouch/fm stop null >/dev/null 2>&1 || true
timeout 8 systemctl --user stop letouch-fm-radio.service >/dev/null 2>&1 || true

rm -f -- "$entry" "$unit" "$pulse_dropin"
timeout 10 systemctl --user daemon-reload
timeout 18 systemctl --user restart pulseaudio.service

if [ -d "$app" ]; then
    rm -rf -- "$app"
fi

echo "Removed LeTouch FM user-space installation and restarted PulseAudio."
echo "Verify stock files remain unchanged and module-letouch-fm is absent:"
echo "  pactl list short modules | grep module-letouch-fm || echo 'OK: module absent'"
