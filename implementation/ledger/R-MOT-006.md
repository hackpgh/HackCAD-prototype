---
requirement: R-MOT-006
title: Belt drive with real lengths
status: implemented
version: 0.2.0
date: 2026-12-30
issue: 110
---

# R-MOT-006 — Belt drive with real lengths

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-30 | implemented | #110 | Belt drive in Assembly lays a GT2 belt round the pulley of a motor and an idler: the length of the loop and the length to buy, or the closed loop that needs the shortest move of the idler; clamp and link in one step of Undo; pulleys out of line, parts in the way and too few teeth are told; the belt is on Print BOM. Tension is not worked out. | [Belts and pulleys](../narrative/architecture/belts.md) |
