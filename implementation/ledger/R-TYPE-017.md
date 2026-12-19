---
requirement: R-TYPE-017
title: Common tools in every project type
status: implemented
version: 0.14.8
date: 2026-12-18
issue: 243
---

# R-TYPE-017 — Common tools in every project type

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.14.8 | 2026-12-18 | implemented | #243 | Built: one list of common tools in data/common_tools.json (Sketch, Extrude, Revolve, Sweep, Loft, Fillet and chamfer, Hole, Pattern, Mirror, Combine, Measure), ahead of each type's own tools on the Model toolbar of every type; the profiles list only their own tools (Text in Woodworking and 3D print, Shell in 3D print, Chamfer in Machining); a space profile's common tools are dropped; All crafts begins with them; a narrow window moves the own tools and Parameters into More first. Revolve, Sweep, Loft and Text stay greyed, as not built. With tool pictures the seventeen tools of a type need more than 1600 px. | [Window and projects](../narrative/architecture/window.md), [Units and project types](../narrative/architecture/units-and-types.md) |
