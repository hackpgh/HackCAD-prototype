---
requirement: R-ASM-003
title: Large assemblies stay quick
status: partial
version: 0.2.0
date: 2026-12-30
issue: 104
---

# R-ASM-003 — Large assemblies stay quick

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-30 | partial | #104 | The check for interference uses the exact shapes, also of sub-assemblies that are drawn simplified (C6). Open: the minimum hardware was not measured | [Assembly](../narrative/architecture/assembly.md), [Explode and interference](../narrative/architecture/assembly-explode.md) |
| 0.2.0 | 2026-12-28 | partial | #103 | A drag uses the lighter meshes too; a part on a slider among 500 parts with 4.2 million triangles moved within 33 ms in 99.4 % of the steps of one run on an Apple M5 Pro. Open: the minimum hardware was not measured, the interference check waits for #104. | [Assembly](../narrative/architecture/assembly.md), [Joints of the assembly](../narrative/architecture/assembly-joints.md) |
| 0.2.0 | 2026-12-28 | partial | #102 | Instances share one mesh and are drawn with lighter meshes; folded sub-assemblies are drawn simplified and named in the status block, files stay exact. 500 parts with 4.2 million triangles turn and drag within 33 ms on an Apple M5 Pro. Open: the minimum hardware was not measured, dragging a jointed part waits for #103, the interference check for #104. | [Assembly](../narrative/architecture/assembly.md) |
