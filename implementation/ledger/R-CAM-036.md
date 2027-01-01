---
requirement: R-CAM-036
title: "Board sequence: drilling, flip and outline"
status: implemented
version: 0.3.0
date: 2026-12-31
issue: 100
---

# R-CAM-036 — Board sequence: drilling, flip and outline

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.3.0 | 2026-12-31 | implemented | #100 | Corrected after a review: every hole without copper is named with its place, and a board with two sides says that its holes are not plated; cut-outs without tabs (#441) and holes drawn as wide rings (#442) are open | [Milling a circuit board](../narrative/architecture/board-milling.md) |
| 0.3.0 | 2026-12-31 | implemented | #100 | A board from files gets its operations in order: isolation, holes from the smallest, outline with four tabs; copper on both sides gets pins and a turned second setup; a missing drill, a hole into a foreign trace and copper near the outline are named; no machine has cut one | [Milling a circuit board](../narrative/architecture/board-milling.md) |
