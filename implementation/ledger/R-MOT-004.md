---
requirement: R-MOT-004
title: Gear geometry, joints made with it, and mesh check
status: implemented
version: 0.2.0
date: 2026-12-30
issue: 109
---

# R-MOT-004 — Gear geometry, joints made with it, and mesh check

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-30 | implemented | #109 | Involute teeth with the foot that the rack leaves, thinned by the backlash; both parts, joints and the link in one step of Undo; teeth lie in gaps; a check over a full turn measures overlap and lost contact and goes out of date. Proven over random pairs on one computer; nothing printed. | [Printed gears](../narrative/architecture/gears.md) |
