#!/usr/bin/env bash
# Fetches the Emscripten SDK at the pinned version, unless the folder already has it (from the cache), and prints the
# lines for $GITHUB_ENV that put it on the path: tools/ci/get_emsdk.sh <folder>  (R-APP-908, the wasm preset)
set -euo pipefail

version=7.0.5
commit=5ae2b4675db7bf3f066f9b2c74f6e45837e2c0dd # the tag 7.0.5 of emscripten-core/emsdk; a tag can be moved
folder=$1

if [ "$(git -C "$folder" rev-parse HEAD 2>/dev/null)" != "$commit" ]; then
    rm -rf "$folder"
    git init --quiet "$folder"
    git -C "$folder" fetch --quiet --depth 1 https://github.com/emscripten-core/emsdk "$commit"
    git -C "$folder" checkout --quiet --detach FETCH_HEAD
fi
"$folder/emsdk" install "$version" >&2
"$folder/emsdk" activate "$version" >&2
# shellcheck disable=SC1091
source "$folder/emsdk_env.sh" >&2
echo "EMSDK=$EMSDK"
echo "PATH=$PATH"
