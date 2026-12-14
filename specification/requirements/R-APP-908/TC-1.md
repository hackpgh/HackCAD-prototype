---
id: TC-1
title: The framework works from Swift
verifies: [C1, C2]
---

**Given** the `HackCADCore.xcframework` built by CI.
**When** a ten-line Swift test links it on macOS and in the iPadOS simulator and calls `hc_create` and `hc_destroy`.
**Then** both calls succeed, and `xcodebuild` lists the three slices `macos-arm64`, `ios-arm64` and `ios-arm64-simulator`.
