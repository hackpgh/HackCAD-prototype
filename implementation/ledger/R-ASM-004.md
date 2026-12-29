---
requirement: R-ASM-004
title: Joint types and solving
status: implemented
version: 0.2.0
date: 2026-12-28
issue: 103
---

# R-ASM-004 — Joint types and solving

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-28 | implemented | #103 | Fixed, Slider, Revolute, Cylindrical, Planar and Ball join placed parts; our own rigid-body solver holds chains and loops and stays on its side; a contradiction moves nothing and names the smallest set of joints; a wrong pick says what is needed; one part stays still. Measured with a four-bar linkage and 500 parts on one computer. | [Joints of the assembly](../narrative/architecture/assembly-joints.md) |
