---
requirement: R-XCH-002
title: Check that meshes are closed
status: implemented
version: 0.20.5
date: 2026-12-21
issue: 51
---

# R-XCH-002 — Check that meshes are closed

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.20.5 | 2026-12-21 | implemented | #51 | exchange::check_facets joins corners closer than 0.001 mm, takes out triangles without an area and looks at every edge (C1, C2); a body that is open or whose step failed is left out and the others are written (C3, C4); Show me draws the open edges in the view (C5). STL only: 3MF is not built yet | [Export](../narrative/architecture/export.md) |
