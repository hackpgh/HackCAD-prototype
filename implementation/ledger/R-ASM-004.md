---
requirement: R-ASM-004
title: Joint types and solving
status: implemented
version: 0.21.4
date: 2026-12-30
issue: 402
---

# R-ASM-004 — Joint types and solving

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.4 | 2026-12-30 | implemented | #402 | As built, no code change: the clauses were corrected to the code at the audit | [Joints of the assembly](../narrative/architecture/assembly-joints.md) |
| 0.2.0 | 2026-12-28 | implemented | #103 | Fixed, Slider, Revolute, Cylindrical, Planar and Ball join placed parts; our own rigid-body solver holds chains and loops and stays on its side; a contradiction moves nothing and names the smallest set of joints; a wrong pick says what is needed; one part stays still. Measured with a four-bar linkage and 500 parts on one computer. | [Joints of the assembly](../narrative/architecture/assembly-joints.md) |
