---
requirement: R-SKT-012
title: Splines and rounded sketch corners
status: implemented
version: 0.10.1
date: 2026-12-15
issue: 175
---

# R-SKT-012 — Splines and rounded sketch corners

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.10.1 | 2026-12-15 | implemented | #175 | The tangent rule where a spline joins a line or arc within 3 degrees (C8) now has its test (R-SKT-012 TC-8 in sketch_suggest_test): a spline 2 degrees off the line gets a tangent rule, one 5 degrees off gets none. Splines, adding and removing points, fillets and their rules hold as before | [Drawing in a sketch](../narrative/architecture/sketch-drawing.md), [Changing a sketch](../narrative/architecture/sketch-editing.md) |
| 0.10.1 | 2026-12-15 | partial | #168 | Audit (#168): splines and fillets hold as before; the tangent rule where a spline joins a line or arc within 3 degrees (C8) is built but its test case TC-8 has no test yet (issue #175) | [Drawing in a sketch](../narrative/architecture/sketch-drawing.md), [Changing a sketch](../narrative/architecture/sketch-editing.md) |
| 0.9.3 | 2026-12-15 | implemented | #16 | Splines with one point entity for each point, tangent ends, closing, adding and removing points; fillets between lines and arcs with a radius dimension, the corner kept as a construction point and the largest radius named | [Drawing in a sketch](../narrative/architecture/sketch-drawing.md), [Changing a sketch](../narrative/architecture/sketch-editing.md) |
