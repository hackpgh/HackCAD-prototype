#!/usr/bin/env bash
# Runs a program built for the iPadOS simulator in a booted simulator (the ios-arm64 preset's emulator): the device
# named by HACKCAD_SIMULATOR, else the one that is booted. tools/ci/simulator.sh <program> [arguments...]
set -euo pipefail
exec xcrun simctl spawn "${HACKCAD_SIMULATOR:-booted}" "$@"
