---
id: R-APP-910
title: Early releases are unsigned builds with an install note
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 910
source: [A-BLD-1.P5, ADR-5.C2, SRC-29#p2, SRC-29#p8]
constrained_by: [A-BLD-1, A-UI-1]
requires: [R-APP-904]
hash: 66d4105d8c48
pins: [specification@0.10.15]
---

C1: A-BLD-1 MUST build release packages with the three desktop presets when a tag `v<major>.<minor>.<patch>` is pushed
C2: A-BLD-1 MUST attach `HackCAD-<version>-macos-arm64.zip`, `-linux-x64.tar.gz` and `-windows-x64.zip` with a SHA-256 list to a GitHub release marked as pre-release for versions below 1.0.0
C3: A-BLD-1 MUST make packages that start on a clean machine without extra downloads
C4: A-BLD-1 MUST put in each package the licence text of every library, with where to get its source, and an `INSTALL.txt` for its own operating system
C5: A-UI-1 MUST show the version of the tag in the app, with `--version` and in problem reports
C6: A-BLD-1 MUST give the macOS package an ad-hoc signature that `codesign --verify` accepts
C7: A-BLD-1 MUST publish nothing when a build or a test of the tagged commit fails
C8: A-BLD-1 MUST ship Qt, Open CASCADE and the other LGPL libraries as separate shared files in each package
C9: A-BLD-1 MUST ignore tags of any other form, such as `v0.1.0-rc`
V1: The tag `v0.1.0-rc` is ignored, `v0.1.0` gives one pre-release with three packages, and each starts on a machine that never had HackCAD
