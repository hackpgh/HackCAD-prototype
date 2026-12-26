---
requirement: R-APP-020
title: Works offline and sends nothing unasked
status: implemented
version: 0.21.0
date: 2026-12-25
issue: 138
---

# R-APP-020 — Works offline and sends nothing unasked

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.0 | 2026-12-25 | implemented | #138 | Audit #354: no clause changed; as built. Built: Settings page Network (DLG-SHELL-03 E6): update check off by default; when on, update_check asks GitHub's latest-release API once at start with only the version and system in the User-Agent, over https; a newer version shows 'HackCAD x is out' and 'Open the release page', opened in the system browser only on a click; file_open opens links only on a click; no usage data; tools/network_check.py and the CI step trace the acceptance steps on Linux for connections (build.network); update_check_test, file_open_test, settings_test | [Tester reports](../narrative/architecture/reports.md) |
| 0.2.0 | 2026-12-22 | implemented | #138 | Settings page Network (DLG-SHELL-03 E6): update check off by default; when on, update_check asks GitHub's latest-release API once at start with only the version and system in the User-Agent, over https; a newer version shows 'HackCAD x is out' and 'Open the release page', opened in the system browser only on a click; file_open opens links only on a click; no usage data; tools/network_check.py and the CI step trace the acceptance steps on Linux for connections (build.network); update_check_test, file_open_test, settings_test | [Tester reports](../narrative/architecture/reports.md) |
