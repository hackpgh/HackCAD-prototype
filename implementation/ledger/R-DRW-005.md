---
requirement: R-DRW-005
title: Import model dimensions
status: partial
version: 0.2.0
date: 2026-12-25
issue: 72
---

# R-DRW-005 — Import model dimensions

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-25 | partial | #72 | Import places the callouts of threaded holes; where holes stand is listed with a pointer to the hole table, which says it. Not built: the callout of a slotted hole, which no issue covers; marking a face as machined (#87), which the placement already puts first | [Drawing sheets](../narrative/architecture/drawings.md) |
| 0.2.0 | 2026-12-25 | partial | #69 | Import places sizes in sections and details too, when the other views do not show them as well, so the depths of the router table top are placed in its section (TC-1 complete). Not built: hole positions and thread callouts (#72); the callout of a slotted hole; marking a face as machined (#87) | [Drawing sheets](../narrative/architecture/drawings.md) |
| 0.2.0 | 2026-12-25 | partial | #68 | Import model dims: import_plan collects the driving sizes of sketches and steps (drawing/sizes), chooses the view and the room for each (import, dimension_room), joins equal holes and radii with a count, lists the rest with the reason; add_dimensions makes an import one undo step and again adds only what is new; dimension_import tests TC-1 to TC-3. Not built: section views, so depths no view shows are listed (#69); hole positions and thread callouts (#72); the callout of a slotted hole; marking a face as machined (#87), which the placement already puts first | [Drawing sheets](../narrative/architecture/drawings.md) |
