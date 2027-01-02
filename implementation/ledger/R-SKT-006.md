---
requirement: R-SKT-006
title: A sketch follows its face and survives losing it
status: implemented
version: 0.19.7
date: 2027-01-02
issue: 428
---

# R-SKT-006 — A sketch follows its face and survives losing it

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.19.7 | 2027-01-02 | implemented | #428 | settled() asks Changes::reach() whether the body below the sketch may have changed by any earlier step, not only by the step the face is named after; settle() repeats places, projected edges and references until nothing changes; a face lost behind the rollback bar leaves the sketch at its last place, not at the origin | [Sketches on planes and faces](../narrative/architecture/sketches.md) |
| 0.19.7 | 2026-12-19 | implemented | #277 | settle() and mark_lost() find the face on the model as it stood before the sketch too: a later step that fails leaves the sketch on its face, not at the origin and not face lost, also after the project is opened | [Sketches on planes and faces](../narrative/architecture/sketches.md) |
| 0.19.6 | 2026-12-19 | implemented | #276 | The place of a sketch on a face is found on the model as it stood before the sketch (before_sketch()), and every step built from the sketch finds the face as the last step of that body before the sketch left it (Step::after): a later join or cut on the face moves neither the drawn sketch nor the solids built from it | [Sketches on planes and faces](../narrative/architecture/sketches.md), [Rebuilding the model](../narrative/architecture/rebuilding.md) |
| 0.8.11 | 2026-12-16 | implemented | #28 | The face is found by its name, also on a divided face or after a line was drawn again. A face that is only likely is offered and never taken by itself; the sketch keeps its plane until then. Fix in the strip opens the repair card | [Sketches on planes and faces](../narrative/architecture/sketches.md), [Names of faces and edges](../narrative/architecture/naming.md) |
| 0.8.11 | 2026-12-15 | implemented | #14 | Every sketch is placed again after each command: it follows its face, stays at its last plane as face lost when the face is gone, returns with the same face and never takes another; banner and Pick a new face in one undo step. Names exist for the faces of extruded rectangles, the only bodies so far | [Sketches on planes and faces](../narrative/architecture/sketches.md), [3D view](../narrative/architecture/viewport.md) |
