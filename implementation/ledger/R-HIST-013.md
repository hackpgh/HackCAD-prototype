---
requirement: R-HIST-013
title: Say which step is being edited and offer the way back
status: implemented
version: 0.2.0
date: 2026-12-30
issue: 424
---

# R-HIST-013 — Say which step is being edited and offer the way back

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-30 | implemented | #424 | C3: Back to latest also moves the rollback bar to the end | [The history of a part](../narrative/architecture/history.md) |
| 0.2.0 | 2026-12-18 | implemented | #34 | StepEdit opens an earlier step again from a double-click or Edit in the timeline, Edit on a face or a face in Split view: a sketch as a sketch, another step in its tool's panel (Extrude, Revolve, Sweep, Loft, Hole, Fillet, Chamfer, Pattern, Mirror, Combine) filled by its load() from the view step_settings. EditBanner shows 'Editing step N of M · name' (M counts every step, suppressed ones too) with Back to latest, the timeline frames the step in amber, neither for the last step. OK or Back to latest sends replace_step once, so one opening is one undo step; a step that cannot be built asks Keep, Discard or Cancel. The model changes at OK, not while values are typed. Tests use a pocket where TC-2 and TC-3 name Shell. All clauses met. | [The history of a part](../narrative/architecture/history.md) |
