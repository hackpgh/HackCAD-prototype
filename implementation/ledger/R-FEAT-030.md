---
requirement: R-FEAT-030
title: Join two bodies with snap fits
status: implemented
version: 0.21.0
date: 2026-12-25
issue: 136
---

# R-FEAT-030 — Join two bodies with snap fits

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.0 | 2026-12-25 | implemented | #136 | Audit #354: no clause changed; as built. Built: every clause is built: dragging hooks belongs to the screen (SCR-MODEL-15 I2), not this requirement | [Snap fits, living hinges, springs and diffusers](../narrative/architecture/print-features.md) |
| 0.20.18 | 2026-12-22 | implemented | #136 | Re-recorded at 0.20.18 (audit #320): strain 2 % by default (a material profile does not set it yet), the error on the body with the catch, each snap fit one Undo, clearance from the printer profile named under it; as built in #136 | [Snap fits, living hinges and springs](../narrative/architecture/print-features.md) |
| 0.2.0 | 2026-12-22 | implemented | #136 | every clause is built: dragging hooks belongs to the screen (SCR-MODEL-15 I2), not this requirement | [Snap fits, living hinges and springs](../narrative/architecture/print-features.md) |
| 0.2.0 | 2026-12-22 | partial | #136 | add_snap_fit and edit_snap_fit put hooks evenly on the two long walls of the catch body, each with an arm long enough for the step's strain (2 % by default), a barb and a 30° ramp, and catches a clearance (printer.slip) larger except at the holding face; an overlap that does not fit fails on the catch body with one that does; hooks cannot be dragged yet | [Snap fits, living hinges and springs](../narrative/architecture/print-features.md) |
