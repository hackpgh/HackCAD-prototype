---
id: R-ELEC-028
title: Openings for buttons and sticks, with the stack-up section
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 28
source: [F-ELEC-5.C4, F-ELEC-5.AC5, F-ELEC-5.AC6, SRC-15#p28, SRC-19#p17]
requires: [R-ELEC-011]
constrained_by: [A-EVAL-1, A-ELEC-1, A-REND-1, A-UI-1]
design: [DLG-ELEC-04.E1, DLG-ELEC-04.E2, DLG-ELEC-04.E3, DLG-ELEC-04.E4, DLG-ELEC-04.E5, DLG-ELEC-04.E6, DLG-ELEC-04.S1, DLG-ELEC-04.S2, DLG-ELEC-04.S3, DLG-ELEC-04.I1, DLG-ELEC-04.I2, DLG-ELEC-04.A1]
hash: b149fbee4404
pins: [specification@0.21.4]
---

C1: A-EVAL-1 MUST cut in the picked shell one opening per control of the board, with the shape of the control's cap (round, cross or stick) and the cap's size plus the clearance, 0.4 mm to start, across its full width.
C2: A-EVAL-1 MUST chamfer the outer edge of each opening by 0.6 mm to start, in one Cutout feature that follows the controls.
C3: A-ELEC-1 MUST work out for a control the height of the cap above the outside of the shell from the board position, switch height, cap height and shell position.
C4: A-REND-1 MUST show a section through the chosen control with switch, cap and opening to scale, updated within 100 ms of a change of the clearance.
C5: A-UI-1 MUST warn when a cap is level with or below the shell's surface, with the distance, and when less than 0.8 mm of wall is left between two openings.
C6: A-ELEC-1 MUST check that the stick can tilt fully in its opening without touching it, and otherwise give the angle at which it touches.
C7: A-ELEC-1 MUST ask for the cap size of a control that has none in the library.
V1: The handheld's front shell gets 11 openings, each 0.4 mm wider than its cap, and the D-pad's is a cross.
<!-- file: TC-1.md -->
---
id: TC-1
title: Openings from caps
verifies: [C1, C2, C7]
---

GoogleTest.
Given a board with a switch under a 9.0 mm round cap and a D-pad with a 22 mm cross cap, when From board is applied to a flat 2 mm shell, then there is a round opening of 9.4 mm and a cross of 22.4 mm across, both with a 0.6 mm chamfer.
When the switch is moved 3 mm, then its opening has moved 3 mm.
Given a control without a cap size, then the result asks for it and no opening is cut for it.
<!-- file: TC-2.md -->
---
id: TC-2
title: Cap height, thin wall and stick
verifies: [C3, C5, C6]
---

GoogleTest.
Given a board top at Z 10, a switch 5 mm high, a cap 4 mm above the switch and a shell from Z 15.8 to Z 17.8, then the cap stands 1.2 mm above the case.
When the shell is moved up by 1.5 mm, then the cap is 0.3 mm below the case and a warning is given.
Given two openings with 0.5 mm of wall between them, then a warning gives 0.5 mm.
Given a stick that tilts 25° and an opening it touches at 20°, then the result is 20°.
<!-- file: TC-3.md -->
---
id: TC-3
title: Handheld openings (S6 step 14)
verifies: [C4]
---

Qt Test.
Given the handheld's front shell and board, when Cutout ▸ From board is chosen and the shell picked, then 11 controls are listed.
When the clearance is changed from 0.4 to 0.6, then the section shows the new gap within 100 ms; after OK the shell has 11 openings.
<!-- file: prose.md -->
**Requirement.** Cutout ▸ From board cuts an opening for every button and stick in the shell that is picked. Each has the shape of its cap and is 0.4 mm wider, so a 9.0 mm cap gets a 9.4 mm opening. The D-pad gets a cross. The outer edges have a 0.6 mm chamfer. Everything is one step in History and follows the controls. On the handheld this makes 11 openings.

While the clearance is changed, a live section through one button shows the switch, the cap and the opening to scale, and how far the cap stands above the case. A cap that ends level with or below the surface is marked, and so are two openings with less than 0.8 mm between them. The stick is checked over its full tilt. A control without a known cap size asks for it.

**Rationale.** How far a cap stands out depends on the switch, the cap and the shell together, and used to show only at assembly (UF-60). "Cap size + 0.4" is the tutorial's clearance. The 0.8 mm and 100 ms are assumed.

**Verification.** Core tests check opening sizes, cap height and stick tilt with round numbers. A shell test does step 14 of the handheld.
