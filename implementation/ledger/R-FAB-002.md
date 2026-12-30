---
requirement: R-FAB-002
title: Reference bodies stay out of everything that is made
status: implemented
version: 0.21.4
date: 2026-12-30
issue: 402
---

# R-FAB-002 — Reference bodies stay out of everything that is made

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.4 | 2026-12-30 | implemented | #402 | As built, no code change: the clauses were corrected to the code at the audit | [How each body is made](../narrative/architecture/processes.md), [Printed plans](../narrative/architecture/plans.md) |
| 0.21.3 | 2026-12-28 | implemented | #82 | The plans' part pages (C2) ask the same rule: only bodies that are cut have a page, a row and a template; bought and printed ones can be seen in the overall and the exploded sheet, reference bodies in none | [How each body is made](../narrative/architecture/processes.md), [Printed plans](../narrative/architecture/plans.md) |
| 0.21.3 | 2026-12-27 | partial | #81 | The cut list, the lumber order and the sheet layout ask the same rule as the exports, so reference bodies and bought parts stay out of them; C4 is tested with the test fit, which shows a part that runs into a reference body. Not met yet: the plans' part pages (#82) of C2 | [How each body is made](../narrative/architecture/processes.md), [Cut list, lumber order and sheet layout](../narrative/architecture/cut-list.md) |
| 0.21.3 | 2026-12-27 | partial | #81 | The cut list, the lumber order and the sheet layout ask the same rule as the exports, so reference bodies and bought parts stay out of them. Not met yet: the plans' part pages (#82) of C2, and of C4 only the shapes are tested, because the overlap check comes with #104 | [How each body is made](../narrative/architecture/processes.md), [Cut list, lumber order and sheet layout](../narrative/architecture/cut-list.md) |
| 0.21.3 | 2026-12-27 | partial | #74 | Audit #371: clauses reworded to the code; as built. Built: One rule, print::counts and bodies_for, says which bodies are in which output. It is asked by STL, STEP, 3MF, DXF, SVG and export by process (C1), the plates, the bed check and the filament slots with their grams (C3) and the parts list (C5); one body picked by hand is exported whatever its process. Not met yet: the cut list, lumber order, sheet layout (#81) and the plans' part pages (#82) of C2 are not built, and of C4 only the shapes are tested, because the overlap check comes with #104. The rule for them is built and tested | [How each body is made](../narrative/architecture/processes.md) |
| 0.2.0 | 2026-12-26 | partial | #74 | One rule, print::counts and bodies_for, says which bodies are in which output. It is asked by STL, STEP, 3MF, DXF, SVG and export by process (C1), the plates, the bed check and the filament slots with their grams (C3) and the parts list (C5); one body picked by hand is exported whatever its process. Not met yet: the cut list, lumber order, sheet layout (#81) and the plans' part pages (#82) of C2 are not built, and of C4 only the shapes are tested, because the overlap check comes with #104. The rule for them is built and tested | [How each body is made](../narrative/architecture/processes.md) |
