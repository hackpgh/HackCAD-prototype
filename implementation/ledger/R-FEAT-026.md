---
requirement: R-FEAT-026
title: Run a profile around picked edges
status: implemented
version: 0.19.15
date: 2026-12-20
issue: 47
---

# R-FEAT-026 — Run a profile around picked edges

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.19.15 | 2026-12-20 | implemented | #47 | Confirmed against the code at specification 0.19.16 in audit #292: sketch's own axes, fit offset, edges of another body read as at the step | [Edge profile](../narrative/architecture/edge-profiles.md) |
| 0.2.0 | 2026-12-20 | implemented | #47 | add_edge_profile and edit_edge_profile run a closed sketch round tangent chains of picked edges, read in the sketch's own X and Y from the face each edge bounds, swept with mitred corners; Cut, Join or New body; a fit grows a cut and shrinks a join; Upside down, Other side and Inset; an open profile and a corner tighter than the profile fail with the edge; edges of another body are read as it was at the step | [Edge profile](../narrative/architecture/edge-profiles.md) |
