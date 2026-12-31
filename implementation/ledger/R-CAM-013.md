---
requirement: R-CAM-013
title: Hole operations from the hole's type
status: implemented
version: 0.2.0
date: 2026-12-30
issue: 93
---

# R-CAM-013 — Hole operations from the hole's type

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-30 | implemented | #93 | Holes get mark, drill, bore and tap from the model: deep ones in steps with the drill out of the hole after each, fitted ones bored to the middle of their limits, a drill of another size only once it is accepted, a tap only in a hole that is there and with its pitch; the note for a machine that cannot tap stands on the operation, there is no setup sheet yet | [Toolpaths for holes, lines and the top](../narrative/architecture/hole-and-line-toolpaths.md) |
