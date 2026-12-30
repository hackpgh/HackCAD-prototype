---
requirement: R-TYPE-006
title: "Toolbar: tool sets and selection"
status: implemented
version: 0.4.5
date: 2026-12-30
issue: 395
---

# R-TYPE-006 — Toolbar: tool sets and selection

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.4.5 | 2026-12-30 | implemented | #395 | C8 and C9 as built: ToolRegister asks for Model (modelWanted) before a tool of Model starts, whoever starts it; worksAnywhere leaves out Measure, Job setup and Print plans; the repair that machined faces had of its own is gone | [Window and projects](../narrative/architecture/window.md), [Printers and the bed check](../narrative/architecture/printers.md), [History and reusing sketches](../narrative/guide/reference/history-and-sketches.md) |
| 0.4.5 | 2026-12-14 | implemented | #8 | Toolbar with switcher, groups and a More menu, filled from one register of tools (ToolRegister) by type, tool set and selection; the switcher also changes the shelves of the library, which are empty so far. A tool that is not built is shown disabled and says so | [Window and projects](../narrative/architecture/window.md) |
