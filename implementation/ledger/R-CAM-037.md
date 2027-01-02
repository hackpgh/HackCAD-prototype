---
requirement: R-CAM-037
title: Height map for shallow cuts
status: implemented
version: 0.3.0
date: 2027-01-01
issue: 101
---

# R-CAM-037 — Height map for shallow cuts

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.3.0 | 2027-01-01 | implemented | #101 | Height map by hand or with a probe; heights in another unit than the machine's, far from the zero, or that do not fit it or each other have to be confirmed | [Height map for shallow cuts](../narrative/architecture/height-map.md) |
| 0.3.0 | 2027-01-01 | implemented | #101 | After a second safety look: heights that do not fit the zero and steps between neighbours are asked about too, so that a whole map or a block of it in the wrong unit gives no G-code; heights are taken only for the grid they were entered for; a height measured where the copper is cut away blocks the G-code | [Height map for shallow cuts](../narrative/architecture/height-map.md) |
| 0.3.0 | 2027-01-01 | implemented | #101 | After a safety review: one named spot for Z in every text and beside each stop for another bit, heights that stand out are confirmed or measured again, points that are cut away are marked, a map that cannot be read stays on and gives no G-code, and the cut goes at least 0.01 mm deeper than the copper | [Height map for shallow cuts](../narrative/architecture/height-map.md) |
| 0.3.0 | 2027-01-01 | implemented | #101 | The copper is measured in a grid by hand, or with a probing program on a machine whose profile has a probe and a block for it; the isolation follows the surface within 0.01 mm, simulation and G-code are checked against it, and heights that are missing, wrong or out of date give no G-code | [Height map for shallow cuts](../narrative/architecture/height-map.md) |
