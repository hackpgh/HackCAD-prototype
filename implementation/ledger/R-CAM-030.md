---
requirement: R-CAM-030
title: Air-cut test and corrections
status: implemented
version: 0.3.0
date: 2026-12-31
issue: 97
---

# R-CAM-030 — Air-cut test and corrections

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.3.0 | 2026-12-31 | implemented | #97 | Air-cut test after a third review: 30 mm free in every direction, paper under the pen at the third stop, a failed test of a shared machine also stops the own versions of other members, each step of the wizard opens at its top | [Setting up a machine](../narrative/architecture/machine-setup.md) |
| 0.3.0 | 2026-12-31 | implemented | #97 | Three stops with resume, a middle move judged by eye, Z over 20 mm, shared failures, results that cannot be saved, unreported tests | [Setting up a machine](../narrative/architecture/machine-setup.md) |
| 0.3.0 | 2026-12-31 | implemented | #97 | After a safety review: the file starts with slow moves of 1 mm and waits, each test has a number, the Z move is measured too, a test that went much too far can be reported and takes readiness away, and the free room is always measured by hand. Open: never run on a real machine | [Setting up a machine](../narrative/architecture/machine-setup.md) |
| 0.3.0 | 2026-12-31 | implemented | #97 | Air-cut test written by the checked G-code writer with the spindle off and nothing below 10 mm; a wrong direction is flipped, a scale up to 5% corrected, more is taken for wrong units, and each correction needs a new test. Open: never run on a real machine | [Setting up a machine](../narrative/architecture/machine-setup.md) |
