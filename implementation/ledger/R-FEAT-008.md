---
requirement: R-FEAT-008
title: Compute previews fast against cached results
status: partial
version: 0.2.0
date: 2026-12-18
issue: 247
---

# R-FEAT-008 — Compute previews fast against cached results

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-18 | partial | #247 | The preview is faster: gap() tests the corners with one classifier per solid and measures between shells only when none touches (13 ms to under 1), the check of a result runs on all cores (11 ms to 6), and the ghost measures only volume and box, keeping those of the body before. 100 previews on 200 faces: median 34 ms, 95th 36 ms (59 and 63 before). The preview tests wait for the block's rebuild before sketching on it. | [Rebuilding the model](../narrative/architecture/rebuilding.md), [Kernel adapter](../narrative/architecture/kernel.md) |
| 0.2.0 | 2026-12-18 | partial | #31 | Previews in the core: hc_request_preview and a previewer thread beside the rebuild (the newest request wins, nothing is kept), the ghost as the faces a step makes or takes away whole, as a coarse mesh. 100 previews of an extrude on a body of 200 faces within 100 ms; fillet, hole and shell do not exist yet to be measured. | [Rebuilding the model](../narrative/architecture/rebuilding.md) |
