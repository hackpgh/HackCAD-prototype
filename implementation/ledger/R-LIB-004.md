---
requirement: R-LIB-004
title: Insert a part as Reference, Part or Footprint
status: implemented
version: 0.21.2
date: 2026-12-27
issue: 74
---

# R-LIB-004 — Insert a part as Reference, Part or Footprint

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.2 | 2026-12-27 | implemented | #74 | Audit #371: clauses reworded to the code; as built. Built: What a mode leaves out now comes from the process of the body: Reference is ref and Footprint bought, both fixed until Insert as changes them; a bought part stays out of exports unless it is picked alone, and a member may choose another process for a part. What is recorded before still holds | [Inserting library parts](../narrative/architecture/inserting-parts.md), [How each body is made](../narrative/architecture/processes.md) |
| 0.2.0 | 2026-12-26 | implemented | #74 | What a mode leaves out now comes from the process of the body: Reference is ref and Footprint bought, both fixed until Insert as changes them; a bought part stays out of exports unless it is picked alone, and a member may choose another process for a part. What is recorded before still holds | [Inserting library parts](../narrative/architecture/inserting-parts.md), [How each body is made](../narrative/architecture/processes.md) |
| 0.2.0 | 2026-12-23 | implemented | #56 | Commands insert_part and edit_part (module library): the part's file kept with library::keep, one library_part step with size, settings as formulas (locked ones refused) and mode preset by the part, as one undo step; changing the mode adds or removes its footprint steps in one step; Reference left out of the parts list and exports, Part in both unless bought, Footprint in the list only (views parts_list, inserted_parts); Insert as with a one-line explanation and Insert in the rail's details; the mode on the tree row, changed by its menu | [Inserting library parts](../narrative/architecture/inserting-parts.md) |
