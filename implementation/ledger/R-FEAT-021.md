---
requirement: R-FEAT-021
title: Split a body with pins, dovetails or screw bosses
status: partial
version: 0.2.0
date: 2026-12-20
issue: 44
---

# R-FEAT-021 — Split a body with pins, dovetails or screw bosses

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-20 | partial | #44 | Split tool and module splits: a body split on an origin plane or a flat face with an offset into a back half on the body and a front half as a body of its own (C1); alignment pins Ø4 x 5 mm with a 0.5 mm chamfer and holes larger by the clearance (C2, C3), spread with 1.2 mm of material round each hole; dovetails with 15 degree sides (C4); screw bosses with tap or insert hole and clearance hole with head seat (C5); printer.slip by default (C6); a plane that misses and each pin or boss without room are named (C7); places kept relative to the cut face's box (C8). Not met: one body per split, not several (C1, E1); pins and bosses cannot be dragged in the view, only placed through the command (C8, I2) | [Split and two-part enclosure](../narrative/architecture/splits.md) |
