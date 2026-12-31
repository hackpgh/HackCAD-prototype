---
requirement: R-APP-021
title: Tutorial engine
status: implemented
version: 0.2.0
date: 2026-12-30
issue: 139
---

# R-APP-021 — Tutorial engine

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-30 | implemented | #139 | Tutorials are files in data/tutorials, read and checked by src/core/tutorials.cpp (a faulty one is refused with the number of the step); the view tutorial says which steps are done from conditions on the model; TutorialMode shows one action at a time with a ring and an arrow at the control, Show me, Skip step, Back, Undo to the last step, Leave tutorial, and goes on later at the same step with the project of the tutorial; tutorials.*, tutorials_test, screens_test | [Built-in tutorials](../narrative/architecture/tutorials.md) |
