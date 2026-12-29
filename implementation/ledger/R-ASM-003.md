---
requirement: R-ASM-003
title: Large assemblies stay quick
status: partial
version: 0.2.0
date: 2026-12-28
issue: 102
---

# R-ASM-003 — Large assemblies stay quick

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-28 | partial | #102 | Instances share one mesh and are drawn with lighter meshes; folded sub-assemblies are drawn simplified and named in the status block, files stay exact. 500 parts with 4.2 million triangles turn and drag within 33 ms on an Apple M5 Pro. Open: the minimum hardware was not measured, dragging a jointed part waits for #103, the interference check for #104. | [Assembly](../narrative/architecture/assembly.md) |
