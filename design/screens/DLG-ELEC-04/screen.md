---
id: DLG-ELEC-04
title: Control openings
status: active
version: pending
rev: 3
area: ELEC
source: [SRC-19#p17, SRC-19#p28, SRC-15#p28]
serves: [F-ELEC-5, F-ELEC-7 (E7 E11 S7)]
satisfies: [F-ELEC-5.AC5, F-ELEC-5.AC6]
maturity: draft
hash: 9e9662d86a94
pins: [definition@0.12.4]
refs: [DLG-ELEC-08]
---

E1: Controls of the board | the buttons, switches and sticks on the board, or its displays | a list with a tick for each opening, in the order of the parts; "One cap for the whole D-pad" makes one row of the four; the row of a display says the size of its window, such as "window 108 mm × 64.8 mm"
E2: Clearance | "Clearance: cap size +" | a value field, 0.4 mm by default, over the full width of the cap; changes the preview and the section at once; for displays it reads "Clearance: picture +" and is 0 mm by default
E3: Chamfer | "Chamfer:" | a value field, 0.6 mm by default; 0 for none
E4: Stack-up section | the control picked in E1 | switch, cap and opening in section, with their sizes, and how far the cap stands above the case
E5: Stick travel | the stick's opening | "✓ Full travel" in green, or the angle at which it touches
E6: Preview | all openings on the shell | dashed
E7: Openings for | "From board" for its controls, "Ports" for its ports, "Displays" for the pictures of its displays; the board, and the part that the openings go into | one board alone is picked already
E8: Cap | "Round", "Cross" or "Stick", and the sizes of the cap picked in E1 | the library has no caps, so the member types them; "Use this size for all round caps without one" fills the others; neck, cap thickness, pivot height and full tilt for a stick only
E9: Openings | for ports: one row per port with the size of its opening, and a row for the finger notch under a card socket | as in the enclosure dialog
E10: What is checked | a text | what was checked against the shell, and what the member has to measure or try
E11: Measure my display | a button under the list of displays, only for displays | opens DLG-ELEC-08; the display is in the project afterwards and can be picked as the board
S1: state no cap size: nothing typed for a control yet → its row ends in "Type the cap size." and it gets no opening
S2: state cap below the surface: → amber "The cap is 0.3 mm below the case. Use a taller cap or a thinner shell."
S3: state openings touch: less than 0.8 mm of wall between two openings → both rows are amber with the distance
S4: state height not typed: the opening is made, and the section asks for the height of the cap
S5: state no board: the project has no board with controls, ports or a display → the hint bar says what to place first, and OK is disabled
S6: state not under the shell, or an opening that reaches over an edge or into another hole: the row says so in amber
S7: state no display: for displays, when the picked board has none or none is there → "The library knows no display here. Measure yours: it takes seven readings." above E11
I1: entry: Cutout in the toolbar, then a click on the board and on the shell
I2: exit: OK adds one Cutout feature that follows the controls, ports or displays; its step opens the same settings
A1: the section's sizes are also given as text
A2: every row can be reached and toggled from the keyboard
