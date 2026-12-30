---
requirement: R-ASM-001
title: Instances of one source
status: partial
version: 0.21.4
date: 2026-12-30
issue: 402
---

# R-ASM-001 — Instances of one source

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.4 | 2026-12-30 | partial | #402 | As built, no code change: the clauses were corrected to the code at the audit. What is not met stays as in the row below | [Assembly](../narrative/architecture/assembly.md), [Joints of the assembly](../narrative/architecture/assembly-joints.md) |
| 0.2.0 | 2026-12-28 | partial | #103 | Joints stay with a kept instance and go with a deleted one. Open: boards and parts of other project files. | [Assembly](../narrative/architecture/assembly.md), [Joints of the assembly](../narrative/architecture/assembly-joints.md) |
| 0.2.0 | 2026-12-28 | partial | #102 | Parts, sub-assemblies and library parts are placed any number of times, each place with only its source and its position; a deleted part leaves a marked box that can get another part. Open: boards and parts of other project files, and joints, which come with their own issues. | [Assembly](../narrative/architecture/assembly.md) |
