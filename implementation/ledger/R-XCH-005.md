---
requirement: R-XCH-005
title: 3MF plates and opening the slicer
status: partial
version: 0.21.0
date: 2026-12-25
issue: 52
---

# R-XCH-005 — 3MF plates and opening the slicer

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.0 | 2026-12-25 | partial | #52 | Audit #354: C3 and C7 as built; a Linux AppImage off the PATH is not found, and opening in a real slicer is not tested. Built: plan_3mf gives Bambu Studio one file with every plate and PrusaSlicer one per plate (C1, C2); out-of-date plates go side by side with a note (C7); Open with lists the two slicers, the printer's first, and Save and open starts the slicer with the files without waiting, found where its installer puts it or as chosen with Choose the program..., which is remembered (C3 to C6); Export 3MF on the Print tab opens it. A Linux AppImage off the PATH is not found; opening in a real slicer is not tested | [Export](../narrative/architecture/export.md), [Orient, supports and packing](../narrative/architecture/print-preparation.md) |
| 0.2.0 | 2026-12-23 | partial | #52 | plan_3mf gives Bambu Studio one file with every plate and PrusaSlicer one per plate (C1, C2); out-of-date plates go side by side with a note (C7); Open with lists the two slicers, the printer's first, and Save and open starts the slicer with the files without waiting, found where its installer puts it or as chosen with Choose the program..., which is remembered (C3 to C6); Export 3MF on the Print tab opens it. A Linux AppImage off the PATH is not found; opening in a real slicer is not tested | [Export](../narrative/architecture/export.md), [Orient, supports and packing](../narrative/architecture/print-preparation.md) |
