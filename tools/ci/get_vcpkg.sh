#!/usr/bin/env bash
# Fetches vcpkg at the commit the manifest pins, without its history: tools/ci/get_vcpkg.sh <folder>
set -euo pipefail

folder=$1
baseline=$(sed -n 's/.*"builtin-baseline": *"\([0-9a-f]\{40\}\)".*/\1/p' vcpkg.json)
if [ -z "$baseline" ]; then
    echo "vcpkg.json names no builtin-baseline" >&2
    exit 1
fi

git init --quiet "$folder"
git -C "$folder" fetch --quiet --depth 1 https://github.com/microsoft/vcpkg "$baseline"
git -C "$folder" checkout --quiet --detach FETCH_HEAD
case "$(uname -s)" in
    MINGW* | MSYS*) "$folder/bootstrap-vcpkg.bat" -disableMetrics ;;
    *) "$folder/bootstrap-vcpkg.sh" -disableMetrics ;;
esac
