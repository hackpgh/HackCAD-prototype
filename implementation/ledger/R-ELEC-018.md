---
requirement: R-ELEC-018
title: Jumpers
status: implemented
version: 0.2.0
date: 2027-01-01
issue: 129
---

# R-ELEC-018 — Jumpers

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2027-01-01 | implemented | #129 | Make jumper turns an open connection or a trace into two pads and a wire; the design check, Route assist, the milling job, the bill of materials and the 3D board know it; it can be a 0 ohm resistor and be turned back into a trace; no jumper from an overlap (#132), no build sheet (R-ELEC-047), nothing was milled | [Promote and jumpers](../narrative/architecture/promote-and-jumpers.md), [Milling a circuit board](../narrative/architecture/board-milling.md) |
