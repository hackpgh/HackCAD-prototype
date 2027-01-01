---
requirement: R-CAM-038
title: Mill this board
status: implemented
version: 0.3.0
date: 2027-01-01
issue: 125
---

# R-CAM-038 — Mill this board

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.3.0 | 2027-01-01 | implemented | #125 | Corrected after a review: an update makes pins anew that stand in or near the changed board, keeps typed depths going through a board of another thickness and lists what it changed; a pin hole in the board stops the G-code | [Milling a circuit board](../narrative/architecture/board-milling.md) |
| 0.3.0 | 2026-12-31 | implemented | #125 | A job from a board with one action, on the one machine that is marked for circuit boards or the one that the member picks; Update job keeps bits, feeds, passes and tabs; a deleted board leaves its job without G-code; one file per side; no machine is marked at first | [Milling a circuit board](../narrative/architecture/board-milling.md), [Setting up a machine](../narrative/architecture/machine-setup.md) |
