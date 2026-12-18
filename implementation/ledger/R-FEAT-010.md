---
requirement: R-FEAT-010
title: Fillet edges in groups
status: partial
version: 0.2.0
date: 2026-12-18
issue: 40
---

# R-FEAT-010 — Fillet edges in groups

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-18 | partial | #40 | Fillet with edge groups: Fillet (F) picks edges into groups A, B, C with a tangent chain, badges beside each edge dragged between groups, sizes, Same as and parameters, Inside corners; core module rounds (add_fillet, edit_fillet). Not met: TC-3's last part, as rounding a sketch corner renames the region and the extrude's edges (R-SKT-011 C3); the double-click loop and Shift (SCR-MODEL-06 I1). | [Fillets and chamfers](../narrative/architecture/rounds.md) |
