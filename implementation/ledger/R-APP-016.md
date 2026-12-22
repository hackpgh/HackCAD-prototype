---
requirement: R-APP-016
title: Hint bar and first actions
status: implemented
version: 0.20.18
date: 2026-12-22
issue: 64
---

# R-APP-016 — Hint bar and first actions

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.20.18 | 2026-12-22 | implemented | #64 | Re-recorded at 0.20.18 (audit #320): the new source criteria F-APP-4.AC7 and AC8 changed no clause; the hint row, its key, choices and first actions are as built | [The hint bar and the error coach](../narrative/architecture/hints-and-coach.md) |
| 0.2.0 | 2026-12-21 | implemented | #64 | WorkspaceFrame::showSelection() ends the hint of an active tool with its key (withKey()) and puts up to three choices of WorkspaceMode::choices() as buttons hintChoice1..3 that call choose(); first actions in the empty project, the empty sketch and the selection hint; empty texts of the tree and the Library rail say what to do first; ValueField::recommend() shows the reason under the value; hints_test TC-1 to TC-3 (TC-1 reads each built tool's first hint). No tool offers choices yet | [The hint bar and the error coach](../narrative/architecture/hints-and-coach.md) |
