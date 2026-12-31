---
requirement: R-CAM-020
title: Simulation finds what could go wrong
status: implemented
version: 0.2.0
date: 2026-12-31
issue: 96
---

# R-CAM-020 — Simulation finds what could go wrong

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-31 | implemented | #96 | The ways between the cuts are those that the G-code has, and are checked like the cuts | [Simulation of a job](../narrative/architecture/toolpath-simulation.md) |
| 0.2.0 | 2026-12-31 | implemented | #94 | Both sides of a job are simulated on the turned blank with its pin holes; registration pins are kept 1 mm away from, and a cut that goes too deep into the board under the blank is a gouge; the length of a real pin is not known | [Simulation of a job](../narrative/architecture/toolpath-simulation.md) |
| 0.2.0 | 2026-12-30 | implemented | #95 | The simulation cuts the blank move by move on 0.1 mm cells and lists gouges, material left, rapids through stock, short bits, clamps and travel; no comparison with another simulator | [Simulation of a job](../narrative/architecture/toolpath-simulation.md) |
