---
requirement: R-FEAT-006
title: Sweep a profile along a path, also on a curved face
status: partial
version: 0.12.4
date: 2026-12-18
issue: 30
---

# R-FEAT-006 — Sweep a profile along a path, also on a curved face

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.12.4 | 2026-12-18 | partial | #30 | Sweep moves closed regions, or a circle of a diameter, along connected lines, arcs or splines of one sketch, open or closed, following the path or kept upright, and says where a path bends too tightly. The core lays a path onto a flat face and the faces that join it smoothly (followFace), but the panel has no Follow face yet, and edges of a body cannot be the path. | [Kernel adapter](../narrative/architecture/kernel.md), [Adding a feature](../narrative/architecture/adding-a-feature.md) |
