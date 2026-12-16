---
requirement: R-SKT-025
title: Rules that are already implied are dropped
status: implemented
version: 0.10.8
date: 2026-12-16
issue: 19
---

# R-SKT-025 — Rules that are already implied are dropped

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.10.8 | 2026-12-16 | implemented | #19 | A rule that the others say already is not added, without an undo step, and the hint bar names it for at least 4 seconds; before, the note could end a little early. A dimension that follows from the others is added as a reference with its size in brackets | [Rules of a sketch](../narrative/architecture/sketch-rules.md) |
