---
requirement: R-TYPE-017
title: Common tools in every project type
status: implemented
version: 0.21.4
date: 2026-12-30
issue: 402
---

# R-TYPE-017 — Common tools in every project type

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.4 | 2026-12-30 | implemented | #402 | As built, no code change: C2 lists turning, engrave, inlay, cut list and printed plans among the woodworking tools | [Window and projects](../narrative/architecture/window.md) |
| 0.21.2 | 2026-12-27 | implemented | #307 | Audit #371: the woodworking tools now include Panel from boards, Cabinet and Drawers; as built. Built: data/profiles/woodworking.json lists Cut from stock, Panel from boards, Joinery, Cabinet, Drawers, Arrange, Test fit and Text after the common tools. What is recorded before still holds | [Window and projects](../narrative/architecture/window.md) |
| 0.19.12 | 2026-12-21 | implemented | #307 | Audit of the implementation site: the clauses were reworded or added by later specification audits to match the code as built; the code was read again and is unchanged by this. What is recorded before still holds. | [Window and projects](../narrative/architecture/window.md) |
| 0.14.9 | 2026-12-18 | implemented | #249 | A selected finished sketch is the use Sketch; Sketch, Extrude, Revolve, Sweep, Loft and Measure take it (C7) | [Window and projects](../narrative/architecture/window.md) |
| 0.14.8 | 2026-12-18 | implemented | #243 | Built: one list of common tools in data/common_tools.json (Sketch, Extrude, Revolve, Sweep, Loft, Fillet and chamfer, Hole, Pattern, Mirror, Combine, Measure), ahead of each type's own tools on the Model toolbar of every type; the profiles list only their own tools (Text in Woodworking and 3D print, Shell in 3D print, Chamfer in Machining); a space profile's common tools are dropped; All crafts begins with them; a narrow window moves the own tools and Parameters into More first. Revolve, Sweep, Loft and Text stay greyed, as not built. With tool pictures the seventeen tools of a type need more than 1600 px. | [Window and projects](../narrative/architecture/window.md), [Units and project types](../narrative/architecture/units-and-types.md) |
