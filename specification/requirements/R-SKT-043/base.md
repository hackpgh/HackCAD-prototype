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
pins: [specification@0.21.4]
---

C1: A-DOC-1 MUST create on Use here ▸ Linked an instance that holds a reference to its source and a placement, and no geometry of its own.
C2: A-EVAL-1 MUST rebuild every linked instance, and the features built from it, when the source changes.
C3: A-DOC-1 MUST refuse to edit the geometry of an instance, and let its placement be changed.
C4: A-UI-1 MUST show a chain chip "Linked · ‹sketch› in ‹part›" on the instance, in the tree and in the history, which goes to the source on a click.
C5: A-UI-1 MUST open the source when an instance is double-clicked, with the banner "Changes affect N parts", where N counts the parts that hold a linked instance of it.
C6: A-DOC-1 MUST turn an instance into an independent copy at the same place on Unlink, as one undo step, so that the solids built from it do not change.
C7: A-EVAL-1 MUST keep an instance's last good shape when its source cannot be solved, and mark the chip red with the reason.
V1: One hole pattern is linked into three parts, changed, and unlinked in one of them.
<!-- file: TC-1.md -->
---
id: TC-1
title: Three parts at once
verifies: [C1, C2, C5]
---

Framework: Qt Test.

**Given** a four-hole pattern at 31 mm in part Plate, linked into the parts Bracket, Cover and Lid, with the holes cut in each.

**When** the instance in Bracket is double-clicked, the spacing becomes 35, and the sketch is finished.

**Then** the source opens with "Changes affect 3 parts"; afterwards the holes are 35 apart in Plate, Bracket, Cover and Lid.
<!-- file: TC-2.md -->
---
id: TC-2
title: Look, do not touch
verifies: [C3, C4]
---

Framework: Qt Test.

**Given** the instance in Bracket.

**When** a hole is dragged; the instance is turned by 90°; its chip is read and clicked.

**Then** the hole does not move by itself; the whole instance turns; the chip reads "Linked · Hole pattern in Plate" and selects the source.
<!-- file: TC-3.md -->
---
id: TC-3
title: Unlink
verifies: [C6]
---

Framework: GoogleTest.

**Given** the three linked parts.

**When** the instance in Lid is unlinked, and then the source's spacing becomes 40.

**Then** Lid's volume does not change at either step and its holes stay 35 apart; the others are at 40.
<!-- file: TC-4.md -->
---
id: TC-4
title: A broken source
verifies: [C7]
---

Framework: GoogleTest.

**Given** the linked pattern.

**When** the source's circle radius is driven by a parameter that fails to evaluate.

**Then** the instances keep their last shape, and their chips carry the source's error.
<!-- file: prose.md -->
**Requirement.** Use here ▸ Linked places a sketch like a copy, but the lines stay those of the source. A chain chip names the source and leads to it. The instance itself cannot be edited, only moved, turned or mirrored.

Double-clicking it opens the source, under a banner such as "Changes affect 3 parts", which counts the parts that hold a linked instance. After Finish sketch, all of them rebuild. Unlink turns an instance into an ordinary copy in the same place, so nothing changes at that moment and it can then go its own way. If the source is broken, the instances keep their last good shape and say so.

**Rationale.** UF-89. Saying how many parts will change before the edit is what makes a link safe. SRC-28 made Linked the default for sketches from another part; the later documents let the member choose each time, and so does this.

**Verification.** One hole pattern is linked into three parts, changed, and unlinked in one of them.

- TC-1 (Qt Test): Three parts at once.
- TC-2 (Qt Test): Look, do not touch.
- TC-3 (GoogleTest): Unlink.
- TC-4 (GoogleTest): A broken source.
