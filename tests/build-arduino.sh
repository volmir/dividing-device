#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if ! command -v arduino-cli >/dev/null; then
    echo "Install arduino-cli, the arduino:avr core and LiquidCrystal first." >&2
    exit 1
fi
arduino-cli compile --fqbn arduino:avr:uno --warnings all dividing_device
arduino-cli compile --fqbn arduino:avr:mega:cpu=atmega2560 --warnings all dividing_device
