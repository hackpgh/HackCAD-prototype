---
requirement: R-HIST-017
title: Rebuild on release when a part is heavy
status: implemented
version: 0.19.10
date: 2026-12-20
issue: 35
---

# R-HIST-017 — Rebuild on release when a part is heavy

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.19.10 | 2026-12-20 | implemented | #35 | SketchPace times its own rebuilds (request to bodies shown); over 1 s it rebuilds on release with the hint 'Large part: it rebuilds when you let go'; two under 500 ms or a new opening restore the pauses. Checked with a slowed pocket, not the toaster model. | [The history of a part](../narrative/architecture/history.md) |
