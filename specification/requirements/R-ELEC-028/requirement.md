---
id: R-ELEC-028
title: Openings for buttons and sticks, with the stack-up section
status: active
version: pending
rev: 1
page: REQ.ELEC
slot: reqs
order: 28
source: [F-ELEC-5.C4, F-ELEC-5.AC5, F-ELEC-5.AC6, SRC-15#p28, SRC-19#p17]
requires: [R-ELEC-011]
constrained_by: [A-EVAL-1, A-ELEC-1, A-REND-1, A-UI-1]
design: [DLG-ELEC-04.E1, DLG-ELEC-04.E2, DLG-ELEC-04.E3, DLG-ELEC-04.E4, DLG-ELEC-04.E5, DLG-ELEC-04.E6, DLG-ELEC-04.S1, DLG-ELEC-04.S2, DLG-ELEC-04.S3, DLG-ELEC-04.I1, DLG-ELEC-04.I2, DLG-ELEC-04.A1]
hash: be674a17716a
pins: [specification@0.21.4]
refs: [A-ELEC-1, A-EVAL-1, A-REND-1, A-UI-1]
---

C1: A-EVAL-1 MUST cut in the picked shell one opening per control of the board, or one cross for the four switches of a D-pad, with the shape of the control's cap (round, cross or stick) and the cap's size plus the clearance, 0.4 mm to start, across its full width.
C2: A-EVAL-1 MUST chamfer the outer edge of each opening by 0.6 mm to start, in one Cutout feature that follows the controls. On a shell that is curved or sloped the chamfer is only as deep where the shell is highest.
C3: A-ELEC-1 MUST work out for a control the height of the cap above the outside of the shell from the board position, switch height, cap height and shell position.
C4: A-REND-1 MUST show a section through the chosen control with switch, cap and opening to scale, updated within 100 ms of a change of the clearance.
C5: A-UI-1 MUST warn when a cap is level with or below the shell's surface, with the distance, and when less than 0.8 mm of wall is left between two openings, measured without their chamfers.
C6: A-ELEC-1 MUST check that the stick can tilt fully in its opening without touching it, and otherwise give the angle at which it touches, when the sizes of its cap and its tilt are typed.
C7: A-ELEC-1 MUST ask for the cap size of a control that has none, and cut no opening for it; the library has no caps, so the member types the sizes.
V1: The handheld's front shell gets 8 openings for its 11 controls, each 0.4 mm wider than its cap, and the D-pad's is one cross over its four switches.
