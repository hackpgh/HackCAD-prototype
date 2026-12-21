---
requirement: R-FEAT-019
title: Mirror a step or body and keep it linked
status: partial
version: 0.20.8
date: 2026-12-21
issue: 306
---

# R-FEAT-019 — Mirror a step or body and keep it linked

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.20.8 | 2026-12-21 | partial | #306 | The kept shape of an independent copy is read by the checked reader, and a list of face names that does not fit it is refused (C7); Keep linked goes off only when the shape can be read back (C8, no test). Not yet: mirroring a whole part at once (C1) | [Patterns, mirror and combine](../narrative/architecture/patterns.md), [Kernel adapter](../narrative/architecture/kernel.md) |
| 0.14.5 | 2026-12-18 | partial | #43 | Mirror tool and step mirror: a body or steps about a project plane at an offset, a flat face or a body's middle across an axis, found again at each rebuild; linked by default; Keep linked off stores the copy as it is (a second undo step). Card 'Copy to the other side', search line 'Makes a matching copy on the other side'. Not yet: mirroring a whole part at once (C1). | [Patterns, mirror and combine](../narrative/architecture/patterns.md) |
