---
requirement: R-XCH-007
title: Send out STEP files
status: implemented
version: 0.2.0
date: 2026-12-21
issue: 53
---

# R-XCH-007 — Send out STEP files

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-21 | implemented | #53 | kernel::write_step writes AP242, or AP214 when chosen, in millimetres (C1) with exact surfaces (C2), an unchanged imported part once with each of its places, names and colours (C3), without references (C4), and the dialog counts threads that are only shown and go out as plain cylinders (C5). TC-M1, opening the file in another CAD program, has not been done | [Export](../narrative/architecture/export.md) |
