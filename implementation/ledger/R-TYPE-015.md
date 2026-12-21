---
requirement: R-TYPE-015
title: Shrink groups of the Show all tools bar
status: implemented
version: 0.17.2
date: 2026-12-21
issue: 307
---

# R-TYPE-015 — Shrink groups of the Show all tools bar

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.17.2 | 2026-12-21 | implemented | #307 | Audit of the implementation site: the clauses were reworded or added by later specification audits to match the code as built; the code was read again and is unchanged by this. What is recorded before still holds. | [Window and projects](../narrative/architecture/window.md) |
| 0.14.11 | 2026-12-18 | implemented | #255 | A group opened by its header shows its tools on the bar: ToolBar::makeRoomFor() shrinks the open groups before it, the nearest first, while one of its tools would be under More; the choice is stored as for a click (C8) | [Window and projects](../narrative/architecture/window.md) |
| 0.8.9 | 2026-12-15 | implemented | #156 | Each group of Show all tools begins with a header that shrinks or opens it, by click, Space or Enter, and with Option (Alt) alone; only tools of open groups go into More, the names of shrunk groups get shorter first, an active tool stays after its header; the shrunk groups are in the member's profile by name; screen readers hear group, state and number | [Window and projects](../narrative/architecture/window.md), [Units and project types](../narrative/architecture/units-and-types.md) |
