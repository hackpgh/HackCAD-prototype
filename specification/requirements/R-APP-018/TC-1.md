---
id: TC-1
title: Packages are complete and signed
verifies: [C1, C5, C7]
---

CI script on the release build.

**Given** the files of a release candidate.
**When** each is checked with `signtool verify`, `codesign --verify --deep`, `spctl --assess` and `stapler validate`; the architectures are read; and the libraries are listed.
**Then** both Windows installers and the macOS app are validly signed and the app is notarised; the macOS app has arm64 and x86_64; six Linux files exist; Open CASCADE, PlaneGCS and Qt are separate dynamic libraries; every file matches its published checksum; and the winget manifest names the same checksum.
