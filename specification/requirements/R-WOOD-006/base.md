---
id: R-WOOD-006
title: Mortise and tenon, dowels and pocket holes
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 6
source: [F-WOOD-3.C1, F-WOOD-3.C2, F-WOOD-3.AC2, F-WOOD-3.AC4, F-WOOD-3.AC5]
constrained_by: [A-EVAL-1, A-KERN-1, M-FEAT-1]
design: [SCR-WOOD-03.E1, SCR-WOOD-03.E3, SCR-WOOD-03.E4]
requires: [R-WOOD-005]
hash: 066d7abd59d9
pins: [specification@0.20.9]
---

C1: A-EVAL-1 MUST make for a mortise and tenon a tenon on the end of the second part, centred on its thickness, by default one third of its thickness rounded to 1/16 in thick, 1 in long and with shoulders of 1/4 in all round, and cut the matching mortise in the first part.
C2: A-EVAL-1 MUST lengthen the second part by the tenon's length, so that the distance between its shoulders stays the same.
C3: A-EVAL-1 MUST make the mortise exactly as large as the tenon plus the fit gap, and as deep as the tenon is long.
C4: A-EVAL-1 MUST report two mortises that meet inside one part, naming both joints.
C5: A-EVAL-1 MUST drill for a dowel joint matching holes in both parts, by default 3/8 in wide, 1 in deep in each part, two of them 1 in from the edges and more at no more than 6 in apart.
C6: A-EVAL-1 MUST drill for pocket holes angled holes at 15° into the second part towards the first, by default two, 1 in from its edges and more at no more than 6 in apart, and add the pocket screws as bought parts.
C7: A-EVAL-1 MUST apply a joint to every similar pair on request, where the pairs have parts of the same stock and section that meet in the same way, as one undoable step.
C8: A-EVAL-1 MUST refuse a tenon or hole that leaves less than 1/8 in of wood in either part, and give the reason.
V1: The coffee table's frame gets eight equal joints and two mortises per leg, and each type leaves matching, non-overlapping parts.
<!-- file: TC-1.md -->
---
id: TC-1
title: The coffee table frame
verifies: [C1, C2, C3, C7]
---

GoogleTest.

**Given** four legs 2 1/4 in square with outside faces 42 × 20 in apart, and aprons 3/4 × 4 in between them, 37 1/2 and 15 1/2 in long, set back 1/4 in,
**when** a mortise and tenon is made on one apron with Apply to all,
**then** there are 8 joints; tenons are 1/4 × 3 1/2 × 1 in; the aprons are 39 1/2 and 17 1/2 in long; each leg has two mortises; total overlap is 0; one Undo removes all eight.
<!-- file: TC-2.md -->
---
id: TC-2
title: Mortises that meet
verifies: [C4]
---

GoogleTest.

**Given** that frame,
**when** the tenons' length becomes 1 3/4,
**then** every leg reports that its two mortises meet, naming the two joints.
<!-- file: TC-3.md -->
---
id: TC-3
title: Dowels and pocket holes
verifies: [C5, C6]
---

GoogleTest.

**Given** a 3/4 × 14 in shelf meeting a side,
**when** a dowel joint and, separately, a pocket-hole joint is made,
**then** each has 3 fasteners, at 1, 7 and 13 in; the dowel holes are coaxial, 3/8 in wide and 1 in deep in both parts (with the side 1 1/2 in thick); the pocket holes are at 15° ± 0.01° and three screws are added as bought parts.
<!-- file: TC-4.md -->
---
id: TC-4
title: Not enough wood
verifies: [C8]
---

GoogleTest.

**Given** a side 3/4 in thick,
**when** a dowel hole 11/16 in deep is asked for,
**then** it is refused, naming the 1/8 in that must remain.
<!-- file: prose.md -->
**Requirement.** - **Mortise and tenon:** a tongue on one part and a matching pocket in the other. The tenon is centred, a third of the part's thickness, 1 in long, with a 1/4 in shoulder all round; the mortise is the same size and as deep as the tenon is long. The part grows by the tenon's length, so the visible length between joints stays the same. If two mortises meet inside a leg, HackCAD says which ones.
- **Dowel:** matching 3/8 in holes, 1 in deep in each part, two or more: 1 in from the edges and no more than 6 in apart.
- **Pocket hole:** holes at 15° from the back of one part into the other, spaced the same way. The screws are added to the shopping list.

Every size can be changed. "Apply to all" repeats a joint on every similar pair in one step, such as all four aprons of a table. At least 1/8 in of wood must remain.

**Rationale.** The tenon of 1/4 in by 1 in with shoulders all round is from SRC-26#p10: 1/4 is a third of 3/4. The 15° angle is that of common pocket-hole jigs. Shoulder width, dowel sizes, spacing and the wood that must remain are assumed.

**Verification.** GoogleTest on the coffee table's frame and on single joints.
