---
id: R-ELEC-037
title: Cables, cable path and cable chain
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 37
source: [F-ELEC-7.C3, F-ELEC-7.C4, F-ELEC-7.AC3, F-ELEC-7.AC4, SRC-15#p28, SRC-19#p8, SRC-22#p18, SRC-27#p20]
requires: [R-ELEC-031, R-ELEC-035]
constrained_by: [A-LIB-1, A-ASM-1, A-ELEC-1, A-EVAL-1, A-UI-1]
design: [SCR-ELEC-06.E6, SCR-ELEC-06.S4, SCR-ELEC-09.E4, SCR-ELEC-09.E6]
hash: 56ba52c9fc0e
pins: [specification@0.21.4]
---

C1: A-LIB-1 MUST provide cables as reference parts with a thickness, two connectors and a smallest bend radius.
C2: A-ASM-1 MUST lay a cable between its two connectors as a smooth curve that leaves each connector straight for at least 5 mm, with points the member can move.
C3: A-ELEC-1 MUST report each cable whose bend is tighter than its smallest, with both radii, and each cable that passes through a body, checked at rest and at both ends of the travel of every joint that moves it.
C4: A-UI-1 MUST ask how a cable travels, as a free cable or in a cable chain, when a joint moves one of its ends.
C5: A-EVAL-1 MUST size a cable chain with a bend radius of the smallest of 18, 28 and 38 mm that is at least the smallest bend of every cable in it, and a length of half the travel plus π times that radius plus 20 mm, rounded up to whole links of 10 mm.
C6: A-ELEC-1 MUST refuse a chain when no radius is large enough, naming the cable.
C7: A-ELEC-1 MUST give a cable in a chain the chain's length plus its fixed runs in the wiring list.
V1: The slider's chain for 500 mm of travel and a cable that bends to 15 mm has a radius of 18 mm and 33 links.
<!-- file: TC-1.md -->
---
id: TC-1
title: Bends
verifies: [C1, C2, C3]
---

GoogleTest.
Given a display cable with a smallest bend of 12 mm whose ends force a bend of 8 mm, then there is one finding with 8 and 12 mm; with a point moved so that the bend is 15 mm there is none.
Given a cable through a wall without an opening, then the finding names the wall.
Given a cable that is free at rest and bends to 9 mm at the end of the travel, then the finding names that position.
<!-- file: TC-2.md -->
---
id: TC-2
title: Chain size
verifies: [C5, C6, C7]
---

GoogleTest.
Given 500 mm of travel and a cable that bends to 15 mm, then the chain has radius 18 mm, 33 links and 330 mm.
Given a cable that bends to 20 mm, then the radius is 28 mm and the length 360 mm.
Given a cable that needs 45 mm, then the chain is refused with that cable's name.
When the travel is changed to 700 mm for the first cable, then the chain has 43 links.
<!-- file: TC-3.md -->
---
id: TC-3
title: The question (S2 step 19)
verifies: [C4]
---

Qt Test.
Given the slider with the pan motor on the carriage, when it is wired, then the panel asks how its cable travels; after Cable chain is chosen, the tree shows a cable chain and the motor's rows have the chain's length in them.
<!-- file: prose.md -->
**Requirement.** Cables, such as the handheld's display cable, are reference parts with a thickness and a smallest bend radius. A cable runs as a smooth curve between its connectors, and its points can be moved. Design check reports a bend that is too tight ("Display cable bends to 8 mm. It needs at least 12 mm.") and a cable that runs through a part. For a moving machine this is checked at both ends of the travel too.

When one end of a wire moves, HackCAD asks whether it hangs free or runs in a cable chain. A chain is sized from the travel and the cables in it: the bend radius is the smallest of 18, 28 and 38 mm that all cables allow, and the length is half the travel plus π times the radius plus 20 mm, in whole 10 mm links. The slider's 500 mm of travel with a cable that bends to 15 mm needs a chain with an 18 mm radius and 33 links (330 mm). The wires in the chain get its length in the wiring list.

**Rationale.** A cable that bends too tightly in a moving axis breaks after some time (SRC-27#p20). The length formula is the usual one for a chain whose fixed end is at the middle of the travel; it, the three radii and the 20 mm are assumed, because the source only names travel and bend radius.

**Verification.** Core tests check bends and chain sizes. A shell test does the cable question of step 19 of the slider.
