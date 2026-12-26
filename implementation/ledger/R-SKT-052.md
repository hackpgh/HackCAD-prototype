---
requirement: R-SKT-052
title: A polygon keeps its number of sides and width
status: implemented
version: 0.21.0
date: 2026-12-25
issue: 338
---

# R-SKT-052 — A polygon keeps its number of sides and width

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.0 | 2026-12-25 | implemented | #338 | The Polygon section has Angle beside Sides and Width (R-SKT-058); a new number of sides keeps the angle of the first corner, also when a size holds it. | [A polygon after it is drawn](../narrative/architecture/polygons.md) |
| 0.19.3 | 2026-12-25 | implemented | #338 | The Polygon section has Angle beside Sides and Width (R-SKT-058); a new number of sides keeps the angle of the first corner, also when a size holds it. | [A polygon after it is drawn](../narrative/architecture/polygons.md) |
| 0.19.3 | 2026-12-21 | implemented | #307 | Audit of the implementation site: the clauses were reworded or added by later specification audits to match the code as built; the code was read again and is unchanged by this. What is recorded before still holds. | [A polygon after it is drawn](../narrative/architecture/polygons.md) |
| 0.18.0 | 2026-12-19 | implemented | #265 | A polygon keeps a record of its construction circle and sides; selecting it shows a Polygon section with Sides (− and +, Up and Down) and Width (number, parameter or formula) between Name and Constraints; a new count redraws it around the same centre, width and first corner as one undo step, drops the rules on removed sides and says how many; 3 to 64 whole sides only; older polygons are found from their shape. A polygon with rounded or chamfered corners keeps its count until they are Sharp. | [A polygon after it is drawn](../narrative/architecture/polygons.md) |
