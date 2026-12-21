---
requirement: R-FEAT-024
title: Cut a socket shaped like the part it holds
status: implemented
version: 0.19.13
date: 2026-12-20
issue: 45
---

# R-FEAT-024 — Cut a socket shaped like the part it holds

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.19.13 | 2026-12-20 | implemented | #45 | Confirmed against the code at specification 0.19.16 in audit #292: as the page describes | [Fits and sockets](../narrative/architecture/fits.md) |
| 0.2.0 | 2026-12-20 | implemented | #45 | Socket: Extrude's Part it holds cuts the held part's outline grown by the fit into a flat face, without cores unless kept, following the part; milled corners get reliefs; a part short of the face or a wall under 0.4 mm is refused with the place | [Fits and sockets](../narrative/architecture/fits.md) |
