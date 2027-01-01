---
requirement: R-CAM-029
title: Guided setup of an unknown machine
status: implemented
version: 0.3.0
date: 2026-12-31
issue: 97
---

# R-CAM-029 — Guided setup of an unknown machine

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.3.0 | 2026-12-31 | implemented | #97 | A copy starts with unreversed axes and says that its bit-change commands were copied and are not tested; a shared version is never replaced without asking and every earlier one is kept. Open: a service that syncs the folder knows nothing of the lock | [Setting up a machine](../narrative/architecture/machine-setup.md) |
| 0.3.0 | 2026-12-31 | implemented | #97 | Machine setup in six steps for a new, copied or known machine: travel never suggested, ranges and other units beside each value, published values named as not measured, kept as Not ready until it is complete, shared with the space as versions. The template blocks other than the summary of the bit change are changed only in the file | [Setting up a machine](../narrative/architecture/machine-setup.md) |
