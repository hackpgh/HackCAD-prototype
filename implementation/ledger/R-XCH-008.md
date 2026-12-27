---
requirement: R-XCH-008
title: Meshes as references
status: implemented
version: 0.21.2
date: 2026-12-27
issue: 74
---

# R-XCH-008 — Meshes as references

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.2 | 2026-12-27 | implemented | #74 | Audit #371: clauses reworded to the code; as built. Built: References are left out of 3MF files, DXF, SVG, export by process and the parts list too, by the rule for the process of a body; one that a member picked alone is exported (C7). What is recorded before still holds | [Import and references](../narrative/architecture/import.md), [How each body is made](../narrative/architecture/processes.md) |
| 0.20.7 | 2026-12-26 | implemented | #74 | References are left out of 3MF files, DXF, SVG, export by process and the parts list too, by the rule for the process of a body; one that a member picked alone is exported (C7). What is recorded before still holds | [Import and references](../narrative/architecture/import.md), [How each body is made](../narrative/architecture/processes.md) |
| 0.20.7 | 2026-12-21 | partial | #53 | Own readers for STL, OBJ and 3MF up to 2,000,000 triangles (C1), only as a reference kept in the project (C2), units asked for with the size shown (C3), grey and see-through with a padlock (C4), moved, hidden and deleted but never changed (C5), corners that attract the pointer in a sketch (C6), left out of STL and STEP files. Not met yet: the parts list and 3MF export of C7 are not built | [Import and references](../narrative/architecture/import.md) |
