---
requirement: R-FEAT-022
title: Make a two-part enclosure in one go
status: partial
version: 0.2.0
date: 2026-12-20
issue: 44
---

# R-FEAT-022 — Make a two-part enclosure in one go

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-20 | partial | #44 | add_enclosure: Shell without an opening, Split at the height with the halves named Front shell and Back shell, and Lip, as one group and one undo step from the Split tool's panel (C1, C2); the lip (wall - clearance) / 2 thick and as high as the wall, the groove with the clearance beside and above (C3); lip on the back shell and printer.slip by default (C4); a wall whose lip is thinner than the nozzle is refused with the smallest wall (C5); each step can be edited by itself afterwards (C6). Not met: the preview does not lift the upper half (C6, S3); the history bar shows the three steps without the group (I3) | [Split and two-part enclosure](../narrative/architecture/splits.md) |
