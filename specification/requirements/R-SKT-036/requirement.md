---
id: R-SKT-036
title: A corner that is too large names the largest that fits
status: active
version: 0.10.36
rev: 1
page: REQ.SKT
slot: reqs
order: 36
source: [F-SKT-7.C5, F-SKT-7.AC4]
constrained_by: [A-DOC-1, A-SOLV-1, A-UI-1]
requires: [R-SKT-034]
design: [SCR-SKETCH-03.S3, SCR-SKETCH-03.I4]
hash: 84efdfbb61d0
pins: [specification@0.10.28]
refs: [A-DOC-1, A-SOLV-1, A-UI-1]
---

C1: A-SOLV-1 MUST refuse a group value for which the two corners of any side together take up more than the side's length; a round of radius r at a corner of inside angle θ takes r / tan(θ/2), and a chamfer takes its distance.
C2: A-SOLV-1 MUST compute the largest value of the group that fits every side while the other groups keep theirs, rounded down to the project's display precision.
C3: A-UI-1 MUST mark the corners and the side in red, say "Too large: the corners take more than their side" under the field, and show "Largest that fits: " with the value as a button.
C4: A-DOC-1 MUST keep the former value in force until a fitting one is given.
C5: A-DOC-1 MUST, when a later change of size makes an accepted value too large, keep the change and mark the group as an error with the largest fitting value.
V1: For each fixture shape the proposed value is accepted, and a value one display step larger is refused.
