---
requirement: R-MOT-001
title: Links between joints
status: implemented
version: 0.2.0
date: 2026-12-30
issue: 108
---

# R-MOT-001 — Links between joints

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-30 | implemented | #108 | Gear pair, belt drive, lead screw and rack and pinion tie the movements of two joints by a ratio from the sizes of the parts; both sides move the other, limits stop all, turns count on past 360 degrees, a link that contradicts is refused by name; steps for the firmware. Measured with 500 parts on one computer. | [Links and motors](../narrative/architecture/assembly-links.md) |
