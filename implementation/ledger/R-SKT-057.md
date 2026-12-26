---
requirement: R-SKT-057
title: Only the sketch can be picked while it is open
status: implemented
version: 0.21.0
date: 2026-12-25
issue: 337
---

# R-SKT-057 — Only the sketch can be picked while it is open

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.0 | 2026-12-25 | implemented | #337 | With a sketch open nothing of the model lights up or is selected, a click there is a click on an empty place and a box selects shapes of the sketch; Project, From part, Pick a new source and Measure still take from the model while they are on; the face the sketch lies on has a light tint in the plane colour under everything of the sketch. | [Sketches on planes and faces](../narrative/architecture/sketches.md), [3D view](../narrative/architecture/viewport.md), [Document store and C interface](../narrative/architecture/document.md) |
