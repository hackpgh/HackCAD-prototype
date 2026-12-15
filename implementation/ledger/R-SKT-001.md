---
requirement: R-SKT-001
title: Sketch entities and geometric rules are solved
status: implemented
version: 0.2.0
date: 2026-12-15
issue: 13
---

# R-SKT-001 — Sketch entities and geometric rules are solved

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-15 | implemented | #13 | solve() solves a sketch's lines, arcs, circles, ellipses and points with PlaneGCS, refuses what cannot be solved, gives the same numbers twice, and keeps the old positions when it fails | [Sketch solver](../narrative/architecture/sketch-solver.md) |
