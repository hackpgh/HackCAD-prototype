---
requirement: R-LIB-005
title: Snap a dragged part into place and propose how it joins
status: partial
version: 0.2.0
date: 2026-12-23
issue: 56
---

# R-LIB-005 — Snap a dragged part into place and propose how it joins

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-23 | partial | #56 | Core only: view part_matches ranks the joints of the footprint's round pieces in the round holes near a point on a flat face (more pieces, equal size, nearest); joints kept by persistent names of body, face and hole with the part's connector, so the part follows its hole; move adds a typed offset. Not built: dragging, live snap within 50 ms (C3), the proposal with Enter, Tab and Esc (C4, C5), typed X, Y, Z and arrow keys in the window except Move for references (C7) | [Inserting library parts](../narrative/architecture/inserting-parts.md) |
