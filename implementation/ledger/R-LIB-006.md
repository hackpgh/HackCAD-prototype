---
requirement: R-LIB-006
title: Cut a part's footprint into its host
status: partial
version: 0.21.1
date: 2026-12-25
issue: 56
---

# R-LIB-006 — Cut a part's footprint into its host

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.1 | 2026-12-25 | partial | #56 | Audit #354: new source only, no clause changed; ticking other bodies in the window (C6) is still not built (#331). Built: Step footprint per host, 'Footprint · <part>', at the joined part's place; round pieces where the host has a hole as large are left out; cut moves and goes with the part; pieces sized by the fit's gap of the host's printer or machine; T-track with L open, a slot of its width and depth, centre-line connector and pilot holes; misses counted on the step and the part kept; the touched body only. Not built: ticking other bodies in the window (C6, edit_part bodies only) | [Inserting library parts](../narrative/architecture/inserting-parts.md) |
| 0.2.0 | 2026-12-23 | partial | #56 | Step footprint per host, 'Footprint · <part>', at the joined part's place; round pieces where the host has a hole as large are left out; cut moves and goes with the part; pieces sized by the fit's gap of the host's printer or machine; T-track with L open, a slot of its width and depth, centre-line connector and pilot holes; misses counted on the step and the part kept; the touched body only. Not built: ticking other bodies in the window (C6, edit_part bodies only) | [Inserting library parts](../narrative/architecture/inserting-parts.md) |
