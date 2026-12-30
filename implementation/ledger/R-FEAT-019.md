---
requirement: R-FEAT-019
title: Mirror a step or body and keep it linked
status: partial
version: 0.20.10
date: 2026-12-30
issue: 347
---

# R-FEAT-019 — Mirror a step or body and keep it linked

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.20.10 | 2026-12-30 | partial | #347 | A copy with a pattern after it on the same body keeps the shape that the mirror made when Keep linked is switched off, so the pattern is not made twice (C5). Not yet: mirroring a whole part at once (C1) | [Patterns, mirror and combine](../narrative/architecture/patterns.md) |
| 0.20.10 | 2026-12-21 | partial | #310 | Keep linked goes off only when the shape can be read back (C8): keep_shape() makes what an unlinked mirror keeps, with the reader as a parameter, and kept_shape tests cover the refusal of a shape that cannot be read back, of a mirror of steps and of a mirror that does not build (R-FEAT-019 TC-4). Not yet: mirroring a whole part at once (C1) | [Patterns, mirror and combine](../narrative/architecture/patterns.md) |
| 0.20.8 | 2026-12-21 | partial | #306 | The kept shape of an independent copy is read by the checked reader, and a list of face names that does not fit it is refused (C7); Keep linked goes off only when the shape can be read back (C8, no test). Not yet: mirroring a whole part at once (C1) | [Patterns, mirror and combine](../narrative/architecture/patterns.md), [Kernel adapter](../narrative/architecture/kernel.md) |
| 0.14.5 | 2026-12-18 | partial | #43 | Mirror tool and step mirror: a body or steps about a project plane at an offset, a flat face or a body's middle across an axis, found again at each rebuild; linked by default; Keep linked off stores the copy as it is (a second undo step). Card 'Copy to the other side', search line 'Makes a matching copy on the other side'. Not yet: mirroring a whole part at once (C1). | [Patterns, mirror and combine](../narrative/architecture/patterns.md) |
