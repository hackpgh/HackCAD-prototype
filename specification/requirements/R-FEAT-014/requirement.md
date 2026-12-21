---
id: R-FEAT-014
title: Make a shell with two layers
status: active
version: 0.19.11
rev: 1
page: REQ.FEAT
slot: reqs
order: 14
requires: [R-FEAT-013]
source: [F-FEAT-4.AC2, F-FEAT-4.AC3]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, M-BODY-1]
design: [SCR-MODEL-07.E4, SCR-MODEL-07.A1]
hash: 8c9f9c77b50a
pins: [specification@0.19.16]
refs: [A-EVAL-1]
---

C1: A-EVAL-1 MUST make, with two layers, an outer wall, a gap and an inner liner of the given sizes, each measured at right angles to the surface.
C2: A-EVAL-1 MUST join the layers by the given number of ribs (0 to 12), evenly spaced along the longest side of the body in the gap under the face opposite the opening (the top of a closed body), with a rib thickness equal to the liner.
C3: A-EVAL-1 MUST return one body when there is at least one rib, and the two bodies Outer and Liner when there is none.
C4: A-EVAL-1 MUST offer the extent "Through all layers" for a cut, which goes through outer wall, gap and liner with the same section.
C5: A-EVAL-1 MUST return an error when wall, gap and liner together do not fit, and name the sum.
V1: The toaster's two-layer shell is measured with rays.
