---
id: R-SKT-043
title: Linked sketches follow their source
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 43
source: [F-SKT-11.C1, F-SKT-11.C2, F-SKT-11.AC1, F-SKT-11.AC2]
constrained_by: [A-DOC-1, A-EVAL-1, A-UI-1]
requires: [R-SKT-039]
design: [SCR-SKETCH-06.E5, SCR-SKETCH-07]
hash: 5086cd53f5c9
pins: [specification@0.10.28]
---

C1: A-DOC-1 MUST create on Use here ▸ Linked an instance that holds a reference to its source and a placement, and no geometry of its own.
C2: A-EVAL-1 MUST rebuild every linked instance, and the features built from it, when the source changes.
C3: A-DOC-1 MUST refuse to edit the geometry of an instance, and let its placement be changed.
C4: A-UI-1 MUST show a chain chip "Linked · ‹sketch› in ‹part›" on the instance, in the tree and in the history, which goes to the source on a click.
C5: A-UI-1 MUST open the source when an instance is double-clicked, with the banner "Changes affect N parts", where N counts the parts that hold a linked instance of it.
C6: A-DOC-1 MUST turn an instance into an independent copy at the same place on Unlink, as one undo step, so that the solids built from it do not change.
C7: A-EVAL-1 MUST keep an instance's last good shape when its source cannot be solved, and mark the chip red with the reason.
V1: One hole pattern is linked into three parts, changed, and unlinked in one of them.
