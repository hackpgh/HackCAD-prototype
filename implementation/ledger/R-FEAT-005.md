---
requirement: R-FEAT-005
title: Revolve a profile
status: implemented
version: 0.14.10
date: 2026-12-18
issue: 254
---

# R-FEAT-005 — Revolve a profile

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.14.10 | 2026-12-18 | implemented | #254 | Revolve takes the X, Y or Z line of the origin and the sketch's own x and y as its axis; drawn, lit under the pointer, named in the panel; a click that takes nothing says why (#254) | [Extrude, Revolve, Sweep and Loft](../narrative/architecture/model-tools.md) |
| 0.12.4 | 2026-12-18 | partial | #30 | Revolve turns closed regions of a sketch about a line of that sketch or its X or Y axis, by an angle up to 360 degrees, as a new body or joined, cut or intersected; faces named from the pieces of the profile. No straight edge of a body as the axis yet, and no arrow to drag the angle. | [Kernel adapter](../narrative/architecture/kernel.md), [Adding a feature](../narrative/architecture/adding-a-feature.md) |
