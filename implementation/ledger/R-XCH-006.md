---
requirement: R-XCH-006
title: Bring in STEP files
status: implemented
version: 0.20.6
date: 2026-12-21
issue: 53
---

# R-XCH-006 — Bring in STEP files

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.20.6 | 2026-12-21 | implemented | #53 | kernel::read_step reads AP203, AP214 and AP242 with their units (C1), a part for each product and a step Import for each place, with names and colours (C2, C3); the shapes are kept in the project by their SHA-256 (C4); damaged files are refused with the reason and faces that cannot be read are counted (C5); the reading runs in a process of its own that Cancel ends (C6); gaps up to 0.01 mm are closed and what stays open is marked as a surface (C7) | [Import and references](../narrative/architecture/import.md) |
