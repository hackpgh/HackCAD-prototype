---
requirement: R-APP-910
title: Early releases are unsigned builds with an install note
status: partial
version: 0.2.0
date: 2026-12-21
issue: 57
---

# R-APP-910 — Early releases are unsigned builds with an install note

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-21 | partial | #57 | Corrected wording of the row below (the version is in --version and tester reports, not in the window title; tags are v1.2.3). tools/package.py makes, checks and sums the packages; release.yml (version, build, publish) runs the same commands on a tag v1.2.3. Proven on macOS arm64 only: C3, C4, C5, C6, C8 by build.package. Not met until run on GitHub: C1, C2, C7, C9 (logic tested by build.release), and C3, C4, C8 for Linux and Windows | [Release packages](../narrative/architecture/release.md) |
| 0.2.0 | 2026-12-21 | partial | #57 | tools/package.py makes, checks and sums the packages of the three systems; release.yml (version, build, publish) runs the same commands on a tag v<major>.<minor>.<patch>; HACKCAD_VERSION sets the version of title, --version and reports. Proven on macOS arm64 only: C3, C4, C5, C6, C8 by build.package (zip 36.6 MB, starts from an unpacked copy, codesign --verify passes). Not met until run on GitHub: C1, C2, C7, C9 (logic tested by build.release), and C3, C4, C8 for Linux and Windows, whose packages were never made | [Release packages](../narrative/architecture/release.md) |
