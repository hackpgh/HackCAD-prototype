---
requirement: R-ASM-010
title: Bill of materials by process
status: implemented
version: 0.2.0
date: 2026-12-31
issue: 123
---

# R-ASM-010 — Bill of materials by process

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-31 | implemented | #123 | Cables and cable chains have a line each in the parts list, on screen, in print and in the CSV file | [Bill of materials](../narrative/architecture/bill-of-materials.md) |
| 0.2.0 | 2026-12-30 | implemented | #120 | The parts list has the wires of the wiring list by colour, with the length to buy and 10 % spare, in the window, the print, the PDF and the CSV file; each wire counts once, and parts with wires that are placed more than once are named | [Bill of materials](../narrative/architecture/bill-of-materials.md), [The wiring list and the pin map](../narrative/architecture/wiring.md) |
| 0.2.0 | 2026-12-30 | implemented | #418 | The count of the placings is one part of the core (assembly::Placings) that the parts list, cut list, lumber order, sheet layout, plan set, print quantities and export by process all use; a test over random placings finds the same numbers in each list | [Bill of materials](../narrative/architecture/bill-of-materials.md) |
| 0.2.0 | 2026-12-30 | implemented | #104 | Print BOM lists what is made and bought by process, counted through all placings, sub-assemblies, patterns and mirrors, with cut lengths, belts, and the parts that are not counted; it is printed, or saved as PDF or CSV. Chips above the assembly tree show only some processes | [Bill of materials](../narrative/architecture/bill-of-materials.md), [How each body is made](../narrative/architecture/processes.md) |
