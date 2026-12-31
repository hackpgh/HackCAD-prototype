---
requirement: R-CAM-024
title: Motion rules in every G-code file
status: implemented
version: 0.2.0
date: 2026-12-31
issue: 96
---

# R-CAM-024 — Motion rules in every G-code file

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-31 | implemented | #96 | Files follow the simulated moves up, across and down, are read back by a reader of their own before all or none are saved, have names that differ, and say for Grbl how arc centres count; no file has run on a machine | [G-code for the machine](../narrative/architecture/g-code.md) |
| 0.2.0 | 2026-12-31 | implemented | #96 | Files follow the simulated moves up, across and down, and are read back by a reader of their own before all or none are saved; no file has run on a machine | [G-code for the machine](../narrative/architecture/g-code.md) |
