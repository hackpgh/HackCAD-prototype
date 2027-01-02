---
id: DLG-ELEC-01
title: Add board
status: active
version: pending
rev: 9
area: ELEC
source: [SRC-19#p4, SRC-19#p5, SRC-21#p3, SRC-28#p10, SRC-16#p22, SRC-18#p37]
serves: [F-ELEC-1 (E1 E3 I2), F-ELEC-2 (E1 E2 I2), F-ELEC-3 (E1 E4 E5 I3), F-ELEC-9 (E1 E6 I4), F-ELEC-7 (E6 I4)]
satisfies: [F-ELEC-1.AC1, F-ELEC-1.AC5, F-ELEC-3.AC1]
maturity: draft
hash: 34ce33bc0f8b
pins: [definition@0.12.4]
refs: [DLG-ELEC-07, SCR-ELEC-01, SCR-ELEC-02, SCR-ELEC-04]
---

E1: Route cards | fixed list: "Draw a board here", "Link a KiCad file", "Proto board", "Reference board", "Game controller" | pick one; each card has a picture and one line: "Mill it in the space", "Made by a fab house", "Plan and test on a breadboard or perfboard", "Type the size of a board you have", "Buttons, stick and Pi, already connected"
E2: Continue | — | enabled once a card is picked; for the card of drawing it closes the dialog and opens the Board view on a millimetre grid with the outline tool active; for the game controller it reads "Add board"; with Proto board picked the same button is E7
E3: File picker | `.kicad_pcb`, `.step`, `.stp` | shown under the cards once the card for KiCad is picked: the line "Pick a .kicad_pcb, .step or .stp file" and Browse…; Continue and a double click on the card open the same file window; the file is read at once in the background, while the line names the file, and the board is linked when it is read; Cancel stops the reading
E4: Proto board types | "Breadboard" ("Full", "Half", "Mini"), "Perfboard", "Stripboard", "Bus-pattern board" | shown under the cards once Proto board is picked; each type shows a thumbnail of its holes and the line "5-hole rows, power rails", "Every pad is separate", "Copper strips", or "Rows and rails, soldered"; the three sizes are buttons on the row of the breadboard that say how many columns and holes they have, and one click on a size picks the breadboard too
E5: Size fields | "Columns" and "Rows" in holes | both shown for Perfboard and Stripboard, Columns alone for Bus-pattern board, which has ten rows and its rails as made; defaults 24 × 18
E6: Reference board routes | — | there is nothing to choose here: Continue opens DLG-ELEC-07, where the measurements are typed or taken from a photo (DLG-ELEC-07.E9)
E7: Add board | — | takes the place of Continue while Proto board is picked and creates the proto board; the button is disabled until a type and a valid size are chosen, and the line beside it says which is missing
S1: state start: nothing picked → Continue is disabled and the line beside it reads "Pick how you want to make the board."
S2: state size not valid: a size outside 1 to 100 holes → the field is outlined in red with "Use 1 to 100 holes."
S3: state file not supported: the file is from another KiCad version → "This file was saved by KiCad 7. HackCAD reads KiCad 9 and 10. In KiCad, choose File ▸ Export ▸ STEP and link that file." with Choose another file (the numbers come from the file and the app)
S4: state file not readable: the file is damaged or is not a board → "HackCAD couldn't read a board in this file." with the first problem found and its line, and Choose another file; nothing is added to the project
I1: entry: Board in the Electronics toolbar, or "Board" in command search; also Place part, a part of the library, Route and Design check while the project has no board, with a line that says why
I2: exit: drawing opens SCR-ELEC-02; the game controller opens it with its parts and traces in place, all of them the member's own to change; a linked file opens SCR-ELEC-02 with the panel of SCR-ELEC-04
I3: exit: a proto board opens SCR-ELEC-01; Netlist and "Breadboard layout" ("Perfboard", "Stripboard" and "Bus-pattern board" for the others, with a number when there are several) appear in the model tree
I4: exit: a reference board opens DLG-ELEC-07
I5: Esc or Cancel closes the dialog and changes nothing
A1: Tab and the arrow keys move between cards, Space picks, Enter continues; each card is announced with its name and its line
