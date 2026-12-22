---
requirement: R-FEAT-031
title: Join two bodies with a living hinge
status: implemented
version: 0.20.18
date: 2026-12-22
issue: 136
---

# R-FEAT-031 — Join two bodies with a living hinge

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.20.18 | 2026-12-22 | implemented | #136 | Re-recorded at 0.20.18 (audit #320): C6 a strip thinner than the nozzle or a gap too small to fold is a red ghost with the reason and no hinge is added; as built in #136 | [Snap fits, living hinges and springs](../narrative/architecture/print-features.md) |
| 0.2.0 | 2026-12-22 | implemented | #136 | add_living_hinge and edit_living_hinge join two bodies side by side by a strip on the bed, rounded into both, over the whole shared edge or a width; a strip under the nozzle and a gap under 3.2 × thickness are refused with the value | [Snap fits, living hinges and springs](../narrative/architecture/print-features.md) |
