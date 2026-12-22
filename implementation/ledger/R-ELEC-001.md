---
requirement: R-ELEC-001
title: Project netlist
status: implemented
version: 0.20.18
date: 2026-12-22
issue: 115
---

# R-ELEC-001 — Project netlist

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.20.18 | 2026-12-22 | implemented | #115 | Re-recorded at 0.20.18 (audit #320): C1 netlist created with the first board, layout or part; C10 files without a circuit open and save unchanged and unknown fields are kept; C11 oversized netlists refused whole with the fault named; all as built in #115 | [The project netlist and the circuit file](../narrative/architecture/electronics.md) |
| 0.2.0 | 2026-12-22 | implemented | #115 | The netlist and layouts as optional keys of the document; six commands, each one Undo; parts numbered by prefix; nets merged keeping the older ID, named nets that would join refused with net_name_conflict; broken or huge netlists in files refused whole; the breadboard view that draws it is not built yet | [The project netlist and the circuit file](../narrative/architecture/electronics.md) |
