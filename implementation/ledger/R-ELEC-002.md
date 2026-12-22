---
requirement: R-ELEC-002
title: Circuit export for HackBench
status: implemented
version: 0.20.18
date: 2026-12-22
issue: 115
---

# R-ELEC-002 — Circuit export for HackBench

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.20.18 | 2026-12-22 | implemented | #115 | Re-recorded at 0.20.18 (audit #320): C7 File > Export circuit is shown only in an electronics project and is grey with 'The circuit has no parts yet.' until a part exists; as built in #115 | [The project netlist and the circuit file](../narrative/architecture/electronics.md) |
| 0.2.0 | 2026-12-22 | implemented | #115 | hc_export_circuit writes the circuit JSON for HackBench, same bytes every time, nothing_to_export with no file; Export circuit in the File menu and the search until the breadboard view is built; milled boards left out | [The project netlist and the circuit file](../narrative/architecture/electronics.md) |
