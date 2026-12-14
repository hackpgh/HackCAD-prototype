---
id: DLG-ELEC-03
title: Enclosure from board
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-16#p23, SRC-19#p18, SRC-19#p19, SRC-23#p13, SRC-27#p21]
serves: [F-ELEC-5]
satisfies: [F-ELEC-5.AC1, F-ELEC-5.AC2, F-ELEC-5.AC3, F-ELEC-5.AC4]
maturity: draft
hash: 3d27d1441845
pins: [definition@0.2.0]
---

E1: Board | the board, linked board, reference board or mounting plate picked | "Pick a board or a mounting plate"
E2: Wall | from the printer profile | 2 mm by default
E3: Clearance | between board edge and wall | 1 mm for a board, 0 mm for a mounting plate
E4: Standoffs | "Screw into plastic", "Heat-set insert", and the screw size | default from the printer profile; height 5 mm
E5: Lid | "Snap fit", "Screws" | the snap fit uses the printer's fit
E6: Fan | "None", "30 mm", "40 mm" on the lid | adds the grille and four screw holes
E7: Openings | one row per port that meets a wall | ticked by default; a row can be unticked; hovering highlights the opening
E8: Finger notch | per opening | offered on card sockets
E9: Vents | parts that get warm | ticked by default over motor drivers
E10: Preview | base and lid | the lid is lifted so the inside can be seen
S1: state nothing picked: OK is disabled, and the hint bar reads "Click a board or a mounting plate."
S2: state no holes: the board has no mounting holes → "This board has no mounting holes. It will rest on corner supports."
S3: state wall too thin: less than the printer can print → "Your printer needs at least 0.8 mm." (the value is the profile's)
S4: state port inside: a port does not reach a wall → its row reads "USB-C is 6 mm from the wall" and is unticked
I1: entry: Enclosure in the toolbar, or right-click a board ▸ Enclosure from board
I2: exit: OK adds "Enclosure base" and "Enclosure lid" with the print chip, and one Enclosure feature in History
I3: a sketch on a wall adds an opening of the member's own
A1: every opening row can be reached and toggled from the keyboard
<!-- file: prose.md -->
This dialog wraps a printable case around a board or a plate of modules. The values come from the printer profile and can be changed.
