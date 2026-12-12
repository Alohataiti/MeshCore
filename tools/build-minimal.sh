#!/usr/bin/env bash
# Минимальный набор архитектурных представителей. См. docs/changes/build-minimal-set.md
set -euo pipefail
cd "$(dirname "$0")/.."

ENVS=(
  Heltec_v3_companion_radio_ble
  heltec_v4_tft_companion_radio_ble
  Heltec_E213_companion_radio_ble
  heltec_v4_companion_radio_wifi
  Generic_ESPNOW_comp_radio_usb
  Generic_E22_sx1262_repeater
  Generic_E22P_sx1262_repeater
  heltec_rc32_companion_radio_ble
  Heltec_t114_companion_radio_ble
  ProMicro_companion_radio_ble
  nucleo_wl55jc_companion_radio_usb
  PicoW_companion_radio_ble
  Heltec_v3_repeater
  Heltec_v3_room_server
  Heltec_v3_sensor
  Heltec_v3_kiss_modem
)

fail=0
for e in "${ENVS[@]}"; do
  echo "=== $e"
  if ! pio run -e "$e"; then
    echo "FAILED: $e" >&2
    fail=1
  fi
done
exit $fail
