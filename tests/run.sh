#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
c++ -std=c++11 -O2 -Wall -Wextra -Werror -pedantic tests/motion_test.cpp -o "$tmp/motion_test"
"$tmp/motion_test"
for board in UNO MEGA2560; do
    c++ -std=c++11 -O2 -Wall -Wextra -Werror -pedantic -I tests/mock -DF_CPU=16000000UL -DARDUINO_AVR_"$board" \
        tests/firmware_test.cpp -o "$tmp/firmware_$board"
    "$tmp/firmware_$board"
done
