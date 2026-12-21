---
requirement: R-HIST-006
title: Repair a lost or likely reference
status: partial
version: 0.19.8
date: 2026-12-21
issue: 307
---

# R-HIST-006 — Repair a lost or likely reference

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.19.8 | 2026-12-21 | partial | #307 | Audit of the implementation site: the clauses were reworded or added by later specification audits to match the code as built; the code was read again and is unchanged by this. What is recorded before still holds. | [Names of faces and edges](../narrative/architecture/naming.md) |
| 0.10.15 | 2026-12-19 | partial | #263 | C11 is tested: a sketch whose face is not found at opening stays where it was, to check, and the file is not changed. Not met, as before: C1 and C4 for modelling steps; C5 does not check that a part exists before the step; C9 shows the whole model while picking | [Names of faces and edges](../narrative/architecture/naming.md) |
| 0.10.15 | 2026-12-17 | partial | #32 | C7: Delete on a step that others use names them and offers Delete, Suppress instead and Cancel; the bar stays after the same step. Not met: C1 and C4 for modelling steps (#40); C5 does not check that a part exists before the step; C9 shows the whole model while picking | [The history of a part](../narrative/architecture/history.md), [Names of faces and edges](../narrative/architecture/naming.md) |
| 0.10.14 | 2026-12-16 | partial | #28 | The card DLG-MODEL-01 with the old place and the candidates in the view, accept, pick another, keep its shape, each one undo step; marks and the count in the status bar; sketches stay and are kept in the file as they are. Not met: C1 and C4 for modelling steps, which have no references in a document yet (#40); C5 does not check that a part exists before the step; C7, as no command of the window deletes a step (#32); C9 shows the whole model while picking | [Names of faces and edges](../narrative/architecture/naming.md), [Sketches on planes and faces](../narrative/architecture/sketches.md), [Projected edges](../narrative/architecture/projected-edges.md), [3D view](../narrative/architecture/viewport.md) |
