---
requirement: R-HIST-005
title: Find each reference again after a rebuild, or say that it is a guess
status: implemented
version: 0.10.14
date: 2026-12-19
issue: 263
---

# R-HIST-005 — Find each reference again after a rebuild, or say that it is a guess

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.10.14 | 2026-12-19 | implemented | #263 | C14 and C15 are tested: without a stored fingerprint a missing name is lost with no candidates; a sketch and a projected edge stay as they were through rebuilds until a guess is accepted | [Names of faces and edges](../narrative/architecture/naming.md) |
| 0.10.14 | 2026-12-16 | implemented | #28 | Each reference has a name and a fingerprint, and is found, likely or lost before its step is computed. Two about equally like are lost. A guess changes nothing that is stored, and a sketch or projected edge stays where it was until somebody accepts it. Documents hold references of sketches and projected edges only; those of steps are tested with steps of the tests | [Names of faces and edges](../narrative/architecture/naming.md), [Rebuilding the model](../narrative/architecture/rebuilding.md), [Sketches on planes and faces](../narrative/architecture/sketches.md), [Projected edges](../narrative/architecture/projected-edges.md) |
