---
requirement: R-SKT-005
title: A sketch attaches to a plane or to any flat face
status: partial
version: 0.8.11
date: 2026-12-15
issue: 14
---

# R-SKT-005 — A sketch attaches to a plane or to any flat face

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.8.11 | 2026-12-15 | partial | #14 | Tool Sketch and add_sketch put a sketch on an origin plane, a parallel of one, a datum plane or a flat face of any part's body, with origin and axes by rule and the face kept by name; a face without a name is refused. Not met: C1 for library parts, which cannot be inserted yet; datum planes have a command but no control | [Sketches on planes and faces](../narrative/architecture/sketches.md), [Document store and C interface](../narrative/architecture/document.md), [Kernel adapter](../narrative/architecture/kernel.md) |
