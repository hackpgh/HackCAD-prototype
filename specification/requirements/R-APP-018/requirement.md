---
id: R-APP-018
title: Installers for each system
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 18
source: [F-APP-5.AC1, F-APP-5.C1, SRC-15#p57, SRC-15#p58, SRC-17#p10]
constrained_by: [A-BLD-1, ADR-5]
hash: 76993478c193
pins: [specification@0.10.28]
---

C1: A-BLD-1 MUST produce for each release: a signed installer for Windows x64 and arm64 with a winget manifest; a signed and notarised universal app for macOS 13 or later; and an AppImage, a Flatpak and a .deb for Linux x64 and arm64.
C2: A-BLD-1 MUST install without administrator rights on Windows for one member, and for all members when an administrator chooses it.
C3: A-BLD-1 MUST include everything needed to run, so that installing and starting need no network.
C4: A-BLD-1 MUST register `.hackcad` files so that a double-click opens them.
C5: A-BLD-1 MUST ship LGPL libraries as separate, replaceable dynamic libraries, with their licences and the address of their source in Help ▸ About.
C6: A-BLD-1 MUST keep projects, settings and recovery data when the app is updated or removed.
C7: A-BLD-1 MUST publish a SHA-256 checksum for each file of a release.
V1: Each package installs on a clean computer without a warning and opens a project.
