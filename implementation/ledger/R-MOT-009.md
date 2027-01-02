---
requirement: R-MOT-009
title: Collisions and tight clearances during motion
status: implemented
version: 0.2.0
date: 2027-01-01
issue: 111
---

# R-MOT-009 — Collisions and tight clearances during motion

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2027-01-01 | implemented | #111 | Built: the whole way of every pair is looked at in steps of at most 1 mm of the fastest point, so a thin part between two moments is found; the first contact with both parts, time and joint values, all of them on request, close passes, and not checked wherever something was not looked at; parts that a joint connects are not compared | [Motion studies](../narrative/architecture/motion-studies.md) |
