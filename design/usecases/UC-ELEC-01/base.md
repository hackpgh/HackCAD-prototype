---
id: UC-ELEC-01
title: Fit an enclosure around a board
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-15#p9, SRC-16#p23, SRC-19#p17, SRC-19#p18, SRC-23#p13, SRC-27#p21]
persona: all
serves: [F-ELEC-5]
realizes: [F-ELEC-5.UC-1, F-ELEC-5.UC-2]
satisfies: [F-ELEC-5.AC1, F-ELEC-5.AC2, F-ELEC-5.AC3, F-ELEC-5.AC4, F-ELEC-5.AC5, F-ELEC-5.AC6]
screens: [DLG-ELEC-03, DLG-ELEC-04, SCR-ELEC-02]
maturity: draft
hash: 478441147e85
pins: [definition@0.3.0, design@0.4.8]
---

G1: Print a case that fits the board, its ports and its buttons.
P1: The project has a board, a linked board, a reference board or a mounting plate.
T1: The member clicks Enclosure, or right-clicks the board and chooses Enclosure from board.
S1: The member picks the board; DLG-ELEC-03 shows a preview with standoffs under the mounting holes.
S2: The member checks wall, clearance, standoffs and lid, which are filled in from the printer profile.
S3: The member checks the list of openings, one for each port that meets a wall.
S4: The member clicks OK; the base and the lid appear with the print chip.
S5: For a board with buttons, the member chooses Cutout ▸ From board and picks the shell; DLG-ELEC-04 lists the controls.
S6: The member watches the section while setting the clearance, and clicks OK.
X1: S3 — a port is not wanted → the member unticks it and its opening disappears.
X2: S3 — a port does not reach the wall → it is listed with its distance and left unticked; the member moves the part or adds a sketch on the wall.
X3: S1 — the board has no mounting holes → corner supports are used, and the dialog says so.
X4: S6 — the cap would sit below the case → the row is amber and suggests a taller cap or a thinner shell.
O1: The project has a base and a lid that follow the board. History shows one Enclosure feature and, for buttons, one Cutout feature.
<!-- file: prose.md -->
This is UC-04 of the design document. It works the same for a drawn, linked or measured board and for a plate of modules. For a handheld, whose two shells are modelled by hand, only steps 5 and 6 are used.
