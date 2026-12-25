---
id: R-LIB-015
title: Repeat an inserted part together with its holes
status: active
version: 0.2.0
rev: 0
page: REQ.LIB
slot: reqs
order: 15
requires: [R-LIB-006, R-FEAT-018]
source: [F-LIB-2.AC3, F-LIB-2.AC4, F-LIB-2.C6]
constrained_by: [A-EVAL-1, A-LIB-1, A-DOC-1]
hash: b13475d0907f
pins: [specification@0.20.18]
---

C1: A-EVAL-1 MUST repeat the footprint cut at every copy when an inserted part is patterned or mirrored.
C2: A-EVAL-1 MUST cut each copy into the host body it touches, also when that is not the host of the original.
C3: A-LIB-1 MUST count every copy in the parts list.
C4: A-EVAL-1 MUST add, move and remove cuts when count or spacing changes, and leave out those of copies that are switched off.
V1: Wheels on a carriage and magnets under a bin are repeated and counted.
<!-- file: TC-1.md -->
---
id: TC-1
title: Wheels on the carriage
verifies: [C1, C3, C4]
---

GoogleTest.

**Given** a 120 × 120 × 6 mm carriage with one V-wheel kit as Footprint, M5 bolt.

**When** it is repeated 2 × 2 with 80 mm; then the spacing becomes 70; then one copy is switched off.

**Then** there are four Ø5.5 holes 80 mm apart and four kits in the list; then 70 mm; then three holes and three kits.
<!-- file: TC-2.md -->
---
id: TC-2
title: Magnets under a bin
verifies: [C1, C2]
---

GoogleTest.

**Given** a 2 × 1 bin whose two feet are still separate bodies, with one magnet in the first foot, 13 mm from the cell's centre in X and Y.

**When** the magnet is repeated 2 × 2 with 26 mm and then 2 × 1 with 42 mm.

**Then** there are eight pockets of Ø5.95 × 2 mm, four in each foot.
<!-- file: prose.md -->
**Requirement.** Repeating or mirroring an inserted part repeats its holes: four wheels give four bolt holes, eight magnets eight pockets. Each copy cuts the body it touches. Changing the count or the spacing changes parts and holes together, and a copy that is switched off has no hole. Every copy counts in the parts list.

**Rationale.** Otherwise the member would have to repeat the part and then its holes, and keep both equal (SRC-27#p11, SRC-25#p12).

**Verification.** The carriage and the bin.
