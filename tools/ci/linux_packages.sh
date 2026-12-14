#!/usr/bin/env bash
# What vcpkg needs from Ubuntu to build Open CASCADE and Qt, and what the memory checks, reports
# and pictures of the screens need (a font). For the 3D view: a Vulkan driver that draws with the processor, because
# these computers have no graphics device, and a display that nobody sees.
set -euo pipefail

clang_version=$(clang++ -dumpversion | cut -d. -f1)
export DEBIAN_FRONTEND=noninteractive
sudo apt-get update -q
sudo apt-get install -y -q --no-install-recommends \
    autoconf autoconf-archive automake bison flex gperf libltdl-dev libtool python3-jinja2 python3-venv \
    libegl1-mesa-dev libgl1-mesa-dev libglu1-mesa-dev \
    libx11-dev libx11-xcb-dev libxext-dev libxi-dev libxkbcommon-dev libxkbcommon-x11-dev libxrender-dev \
    '^libxcb.*-dev$' \
    fontconfig fonts-dejavu-core \
    libvulkan1 mesa-vulkan-drivers xauth xvfb \
    doxygen "libclang-rt-$clang_version-dev" "llvm-$clang_version"
