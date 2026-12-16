---
requirement: R-HIST-004
title: Name faces and edges by how they were made
status: implemented
version: 0.10.14
date: 2026-12-16
issue: 28
---

# R-HIST-004 — Name faces and edges by how they were made

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.10.14 | 2026-12-16 | implemented | #28 | Every face has a name made of step, source and role, from the history of the kernel's operations, kept with the result of the step in the cache. Edges and corners are named by their faces, pieces and merged faces keep their names, and equal ones get a weak number. The same with other orders, after undo and after opening. The file has the version of the rules, and older files are brought over. Names for holes, fillets, patterns and copies are tested with steps of the tests | [Names of faces and edges](../narrative/architecture/naming.md), [Kernel adapter](../narrative/architecture/kernel.md), [Project files and recovery](../narrative/architecture/files.md) |
