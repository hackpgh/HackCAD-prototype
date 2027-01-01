---
id: DLG-ELEC-03
title: Enclosure from board
status: active
version: pending
rev: 2
area: ELEC
source: [SRC-16#p23, SRC-19#p18, SRC-19#p19, SRC-23#p13, SRC-27#p21]
serves: [F-ELEC-5]
satisfies: [F-ELEC-5.AC1, F-ELEC-5.AC2, F-ELEC-5.AC3, F-ELEC-5.AC4]
maturity: draft
hash: a25220922912
pins: [definition@0.12.4]
---

E1: Board | the board drawn in the project, module, reference board or mounting plate picked | "Pick a board or a mounting plate"
E2: Wall | checked against the printer profile | 2 mm by default
E3: Clearance | between board edge and wall | 1 mm for a board, 0 mm for a mounting plate
E4: Standoffs | "Heat-set insert", "Screw into plastic", the screw size, and the height | inserts and "Largest that fits" by default; height 5 mm, and more when parts below the board need it; the screws used are named
E5: Lid | "Snap fit", "Screws" | the snap fit uses the printer's fit
E6: Fan | "None", "30 mm", "40 mm" on the lid | adds the grille and four screw holes; a fan the lid is too small for is refused
E7: Openings | one row per port, with the size of its opening | ticked by default when the port meets a wall; a row can be unticked; the openings show in the preview; a port that reaches into the wall, or whose height is not known, says so
E8: Finger notch | a row under the opening of a card socket | off until ticked
E9: Vents | "Over parts that get warm", with the parts named below | ticked by default; not offered when no part is marked as warm
E10: Preview | base and lid | the lid is lifted so the inside can be seen
E11: The case | outside and inside size, and what is not checked | the text says that the case fits the sizes HackCAD has for the board and that the member measures the board and the plugs; parts whose height is not known are named
S1: state nothing picked: OK is disabled, and the hint bar reads "Click a board or a mounting plate."
S2: state no holes: the board has no mounting holes → "This board has no mounting holes. It will rest on corner supports." and "They carry it, and nothing holds it down."
S3: state wall too thin: less than the printer can print → "Your printer needs at least 0.8 mm." (the value is the profile's)
S4: state port inside: a port does not reach a wall → its row reads "USB-C is 6 mm from the wall" and is unticked
I1: entry: Enclosure in the toolbar, or right-click a board ▸ Enclosure from board
I2: exit: OK adds "Enclosure base" and "Enclosure lid" with the print chip; the lid's own step opens the same settings
I3: a sketch on a wall adds an opening of the member's own
A1: every opening row can be reached and toggled from the keyboard
