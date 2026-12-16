---
requirement: R-PRM-004
title: Rename and delete without breaking uses
status: partial
version: 0.2.0
date: 2026-12-16
issue: 22
---

# R-PRM-004 — Rename and delete without breaking uses

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-16 | partial | #22 | The panel renames and deletes, and the question about a used parameter is opened from it; a clicked place is shown (C7). Not met: replacing by the value is refused where one text cannot keep every size; tests use extrudes in place of a shell | [Parameters and formulas](../narrative/architecture/parameters.md) |
| 0.2.0 | 2026-12-15 | partial | #21 | Rename, delete and replace as one undo step, and the question DLG-PARAM-02. Not met: a clicked place in another parameter highlights nothing until there is a parameters table (C7), and replacing by the value is refused where one text cannot keep every size; tests use extrudes in place of a shell; no panel opens the question yet | [Parameters and formulas](../narrative/architecture/parameters.md) |
