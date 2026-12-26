---
requirement: R-PRM-010
title: Printer, material and library values
status: partial
version: 0.9.1
date: 2026-12-26
issue: 73
---

# R-PRM-010 — Printer, material and library values

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.9.1 | 2026-12-26 | partial | #73 | stock. in formulas now comes from the stock of the part, or that of the project, and from a milled size; the link From (stock) closes the panel and opens the stock in the properties (C7). Not met: HackCAD brings no printer or material values yet (C8), and the link of a printer value is off | [Parameters and formulas](../narrative/architecture/parameters.md), [Lumber and sheet goods](../narrative/architecture/stock.md) |
| 0.9.1 | 2026-12-15 | partial | #23 | printer., stock. and the exposed settings of other parts in formulas, read-only, kept as a copy in the project, with the last value beside a reason when one is missing. Not met: HackCAD brings no printer or material values and nothing in the app chooses a source yet, so only tests supply them (C8), and the link to where a locked value is set is disabled (C7) | [Parameters and formulas](../narrative/architecture/parameters.md) |
