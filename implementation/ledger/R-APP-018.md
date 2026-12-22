---
requirement: R-APP-018
title: Installers for each system
status: partial
version: 0.2.0
date: 2026-12-22
issue: 138
---

# R-APP-018 — Installers for each system

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-22 | partial | #138 | tools/pack/installers.py and package.py installer/winget/notarise: a per-member Inno Setup installer for Windows x64 (admin may choose all members; .hackcad registered under HKA), a .deb for Linux x64 (/opt/hackcad, /usr/bin/hackcad, desktop entry and MIME type for .hackcad), .hackcad document type in the macOS Info.plist, winget manifests as a release artifact, SHA256SUMS over every release file (C7); release.yml signs (macOS Developer ID, Windows signtool) and notarises only when the secrets exist, else logs a notice and skips; test_installers. Not met: no certificates yet so nothing is signed or notarised; macOS arm64 only (not universal); no Windows or Linux arm64; no AppImage or Flatpak; .deb names no Depends; licences in Help > About (C5) missing; the Inno compile, dpkg install and signing run only on GitHub and are unproven here | [Release packages](../narrative/architecture/release.md) |
