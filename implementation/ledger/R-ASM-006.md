---
requirement: R-ASM-006
title: Joint suggestions, automatic fixed joints and Make it move
status: implemented
version: 0.21.4
date: 2026-12-30
issue: 402
---

# R-ASM-006 — Joint suggestions, automatic fixed joints and Make it move

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.4 | 2026-12-30 | implemented | #402 | As built, no code change: offers look at the shaft or flat face under the pointer, holes are cut only for a footprint or a mount, automatic joints only while Assembly is shown, and every accepted suggestion is a fixed joint (C9) | [Joints of the assembly](../narrative/architecture/assembly-joints.md) |
| 0.2.0 | 2026-12-28 | implemented | #103 | A library part dropped on a placed part gets joints offered in order, with Enter, Tab and Esc; holes are cut only when one is accepted in Footprint mode; loose parts that touch are fixed by themselves; Make it move leads from Model to the joint. Parts drawn in the project get no offers. | [Joints of the assembly](../narrative/architecture/assembly-joints.md) |
