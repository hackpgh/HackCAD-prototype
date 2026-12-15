---
requirement: R-TYPE-004
title: Main window with fixed regions
status: implemented
version: 0.8.10
date: 2026-12-15
issue: 168
---

# R-TYPE-004 — Main window with fixed regions

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.8.10 | 2026-12-15 | implemented | #168 | Audit (#168): C3 holds: rails below 1440 px times the interface scale (workspace_frame.cpp, workspaces_test); C7 stays a known limit of the page | [Window and projects](../narrative/architecture/window.md) |
| 0.2.0 | 2026-12-14 | partial | #8 | One frame for all workspaces with the twelve regions in fixed places, panels that collapse to rails below 1440 px, and window size and panel widths remembered. Not met: C7 (TC-3), because the core works on the thread of the window, so a long rebuild holds it up until the evaluator (#27) | [Window and projects](../narrative/architecture/window.md) |
