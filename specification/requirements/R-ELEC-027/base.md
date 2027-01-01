---
id: R-ELEC-027
title: Port openings, finger notch and vents
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 27
source: [F-ELEC-5.C3, F-ELEC-5.AC2, F-ELEC-5.AC3, F-ELEC-5.AC4, SRC-15#p28, SRC-19#p18, SRC-27#p21]
requires: [R-ELEC-026]
constrained_by: [A-EVAL-1, A-ELEC-1, A-UI-1]
design: [DLG-ELEC-03.E7, DLG-ELEC-03.E8, DLG-ELEC-03.E9, DLG-ELEC-03.S4, DLG-ELEC-03.A1]
hash: 25af1704e497
pins: [specification@0.21.4]
---

C1: A-EVAL-1 MUST cut an opening for each port whose front lies within 3 mm of the inside of a wall it faces, with the port's shape made 1 mm larger on every side.
C2: A-EVAL-1 MUST do the same for a shell that the member modelled, through Cutout ▸ Ports with a board and a shell picked.
C3: A-ELEC-1 MUST list ports that are further from the wall as not reaching it, with the distance, and leave them without an opening.
C4: A-EVAL-1 MUST leave out the opening of a port that the member has turned off.
C5: A-EVAL-1 MUST move an opening with its port when the board or the part moves.
C6: A-EVAL-1 MUST add, when asked for on a card socket, a half-round finger notch 12 mm wide and 6 mm deep, centred on the opening.
C7: A-EVAL-1 MUST cut vent slots 2 mm wide and 2 mm apart in the lid over each part that runs warm, covering its outline, unless they are turned off.
V1: A USB-C port of 9 × 3.2 mm gets an opening of 11 × 5.2 mm that follows it when it moves.
<!-- file: TC-1.md -->
---
id: TC-1
title: Openings
verifies: [C1, C3, C4, C5]
---

GoogleTest.
Given a board with a 9 × 3.2 mm USB-C port at the edge in an enclosure with 1 mm clearance, then the wall has one opening of 11 × 5.2 mm centred on the port.
When the port is moved 5 mm along the edge, then the opening has moved 5 mm; when it is turned off, then the wall is closed.
Given a port 6 mm from the wall, then there is no opening and the list gives 6.0 mm.
<!-- file: TC-2.md -->
---
id: TC-2
title: Notch and vents
verifies: [C6, C7]
---

GoogleTest.
Given a microSD socket with the notch turned on, then the wall has a half-round notch 12 mm wide and 6 mm deep centred on its opening.
Given a plate with two warm drivers of 20 × 15 mm, then the lid has slots over both and none elsewhere; with vents off it has none.
<!-- file: TC-3.md -->
---
id: TC-3
title: Handheld ports (S6 step 15)
verifies: [C2]
---

Qt Test.
Given the handheld's back shell and board, when Cutout ▸ Ports is chosen, the finger notch is ticked on microSD and OK clicked, then the shell has openings for USB-C, microSD and the power switch, and the microSD one has the notch.
<!-- file: prose.md -->
**Requirement.** Wherever a port faces a wall and is within 3 mm of it, the case gets an opening of the port's shape, 1 mm larger on every side. A 9 × 3.2 mm USB-C port gets 11 × 5.2 mm. This works in the Enclosure dialog, and with Cutout ▸ Ports for a shell the member has modelled, such as the back of the handheld.

Every port is listed. One that does not reach the wall is shown with its distance and gets no opening. One that is not wanted can be turned off. Openings move with their ports.

A card socket can have a finger notch, a half-round dip 12 mm wide and 6 mm deep, so the card can be pressed. Parts that run warm, such as motor drivers, get vent slots in the lid above them.

**Rationale.** Openings that come from the ports cannot be in the wrong place, and the 1 mm is the tutorial's clearance (SRC-19#p18). A push-push card cannot be released without room for a finger (UF-64). The 3 mm reach and the notch and slot sizes are assumed.

**Verification.** Core tests measure openings, move a port and add a notch. A shell test cuts the handheld's ports as in step 15.
