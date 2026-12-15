#!/usr/bin/env bash
# HackCADCore.xcframework, from the core and Open CASCADE linked statically (R-APP-908 C2, TC-1).
#
#   tools/ci/xcframework.sh configure   configures the two slices the ios-arm64 preset does not build: iPadOS devices
#                                       and macOS (static libraries; nothing of these is shipped)
#   tools/ci/xcframework.sh pack        builds the core of the three slices, packs build/HackCADCore.xcframework with
#                                       the C interface header, and calls it from Swift on the Mac and in the simulator
#
# The simulator slice is the build folder of the ios-arm64 preset. Run from the root of the repository.
set -euo pipefail

device=build/ios-arm64-device
mac=build/mac-arm64-static
simulator=build/ios-arm64
framework=build/HackCADCore.xcframework

case "${1:-}" in
configure)
    cmake --preset ios-arm64 -B "$device" -DVCPKG_TARGET_TRIPLET=arm64-ios-release -DCMAKE_OSX_SYSROOT=iphoneos \
        -DBUILD_TESTING=OFF -DCMAKE_CROSSCOMPILING_EMULATOR= -DVCPKG_INSTALL_OPTIONS=--clean-after-build
    cmake --preset mac-arm64 -B "$mac" -DVCPKG_TARGET_TRIPLET=arm64-osx-release -DHACKCAD_BUILD_SHELL=OFF \
        -DBUILD_TESTING=OFF -DVCPKG_INSTALL_OPTIONS=--clean-after-build
    ;;
pack)
    arguments=()
    for folder in "$device" "$simulator" "$mac"; do
        cmake --build "$folder" --target hackcad_core
        triplet=$(sed -n 's/^VCPKG_TARGET_TRIPLET:STRING=//p' "$folder/CMakeCache.txt")
        # One library: the core with the kernel adapter in it, and every Open CASCADE toolkit.
        libtool -static -no_warning_for_no_symbols -o "$folder/libHackCADCore.a" "$folder/libhackcad_core.a" \
            "$folder"/vcpkg_installed/"$triplet"/lib/libTK*.a
        headers="$folder/framework-headers"
        rm -rf "$headers"
        mkdir -p "$headers"
        cp -R include/hackcad "$headers/"
        cp tests/swift/module.modulemap "$headers/"
        arguments+=(-library "$folder/libHackCADCore.a" -headers "$headers")
    done
    rm -rf "$framework"
    xcodebuild -create-xcframework "${arguments[@]}" -output "$framework"
    echo "Slices: $(plutil -extract AvailableLibraries json -o - "$framework/Info.plist" \
        | python3 -c 'import json,sys; print(" ".join(sorted(l["LibraryIdentifier"] for l in json.load(sys.stdin))))')"

    # A ten-line Swift program against the framework, on this Mac and in the simulator. Everything is built for the
    # systems of the SDK, as vcpkg builds the libraries.
    xcrun --sdk macosx swiftc -I "$framework/macos-arm64/Headers" \
        -L "$framework/macos-arm64" -lHackCADCore tests/swift/smoke.swift -o build/swift-smoke-macos
    build/swift-smoke-macos
    xcrun --sdk iphonesimulator swiftc \
        -target "arm64-apple-ios$(xcrun --sdk iphonesimulator --show-sdk-version)-simulator" \
        -I "$framework/ios-arm64-simulator/Headers" -L "$framework/ios-arm64-simulator" -lHackCADCore \
        tests/swift/smoke.swift -o build/swift-smoke-simulator
    tools/ci/simulator.sh "$PWD/build/swift-smoke-simulator"
    ;;
*)
    echo "usage: tools/ci/xcframework.sh configure|pack" >&2
    exit 2
    ;;
esac
