#!/usr/bin/env bash
# HackCADCore.xcframework, from the core and the static libraries CMake lists for it (R-APP-908 C2, TC-1); the
# libraries it lists as separate (PlaneGCS, LGPL) go into an xcframework each.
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
    separate=() # "<folder> <library file>" of each library that stays apart
    for folder in "$device" "$simulator" "$mac"; do
        cmake --build "$folder" --target hackcad_core
        # The libraries of the core, as CMake knows them (cmake/HackCADLibraryList.cmake): no name is written here.
        list="$folder/hackcad_core_libraries.txt"
        [ -f "$list" ] || { echo "xcframework.sh: $list is missing: configure $folder first" >&2; exit 1; }
        merge=()
        while read -r kind file; do
            [ -f "$file" ] || { echo "xcframework.sh: $folder: the build has no $file, which the core needs" >&2; exit 1; }
            case "$kind" in
            merge) merge+=("$file") ;;
            separate) separate+=("$folder $file") ;;
            *) echo "xcframework.sh: $folder: $file is not a static library ($kind); a slice holds static libraries only" >&2
               exit 1 ;;
            esac
        done <"$list"
        # One library: the core with the kernel adapter in it, and every library the core links that is not separate.
        libtool -static -no_warning_for_no_symbols -o "$folder/libHackCADCore.a" "$folder/libhackcad_core.a" "${merge[@]}"
        headers="$folder/framework-headers"
        rm -rf "$headers"
        mkdir -p "$headers"
        cp -R include/hackcad "$headers/"
        cp tests/swift/module.modulemap "$headers/"
        arguments+=(-library "$folder/libHackCADCore.a" -headers "$headers")
    done
    rm -rf "$framework"
    xcodebuild -create-xcframework "${arguments[@]}" -output "$framework"
    # The separate libraries (LGPL, so that they can be replaced) are not folded into the core: one xcframework each,
    # named by the library, without headers (the core's interface does not show them).
    names=$(for entry in "${separate[@]:-}"; do [ -n "$entry" ] && basename "${entry#* }" .a | sed 's/^lib//'; done | sort -u)
    for name in $names; do
        library_arguments=()
        for entry in "${separate[@]}"; do
            [ "$(basename "${entry#* }" .a)" = "lib$name" ] && library_arguments+=(-library "${entry#* }")
        done
        rm -rf "build/$name.xcframework"
        xcodebuild -create-xcframework "${library_arguments[@]}" -output "build/$name.xcframework"
    done
    # The link line of a slice: the core, then each separate library from its own xcframework.
    link() {
        local slice=$1
        printf '%s\n' -L "$framework/$slice" -lHackCADCore
        for name in $names; do printf '%s\n' -L "build/$name.xcframework/$slice" "-l$name"; done
    }
    echo "Slices: $(plutil -extract AvailableLibraries json -o - "$framework/Info.plist" \
        | python3 -c 'import json,sys; print(" ".join(sorted(l["LibraryIdentifier"] for l in json.load(sys.stdin))))')"

    # A ten-line Swift program against the framework, on this Mac and in the simulator. Everything is built for the
    # systems of the SDK, as vcpkg builds the libraries.
    xcrun --sdk macosx swiftc -I "$framework/macos-arm64/Headers" \
        $(link macos-arm64) tests/swift/smoke.swift -o build/swift-smoke-macos
    build/swift-smoke-macos
    xcrun --sdk iphonesimulator swiftc \
        -target "arm64-apple-ios$(xcrun --sdk iphonesimulator --show-sdk-version)-simulator" \
        -I "$framework/ios-arm64-simulator/Headers" $(link ios-arm64-simulator) \
        tests/swift/smoke.swift -o build/swift-smoke-simulator
    tools/ci/simulator.sh "$PWD/build/swift-smoke-simulator"
    ;;
*)
    echo "usage: tools/ci/xcframework.sh configure|pack" >&2
    exit 2
    ;;
esac
