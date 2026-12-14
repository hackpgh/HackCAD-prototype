---
requirement: R-TYPE-004
title: Main window with fixed regions
status: partial
version: 0.2.0
date: 2026-12-14
issue: 8
---

# R-TYPE-004 — Main window with fixed regions

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-14 | partial | #8 | One frame for all workspaces with the twelve regions in fixed places, panels that collapse to rails below 1440 px, and window size and panel widths remembered. Not met: C7 (TC-3), because the core works on the thread of the window, so a long rebuild holds it up until the evaluator (#27) | [Window and projects](../narrative/architecture/window.md) |
