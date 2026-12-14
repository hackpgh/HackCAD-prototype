---
id: DLG-ELEC-04
title: Control openings
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-19#p17, SRC-19#p28, SRC-15#p28]
serves: [F-ELEC-5]
satisfies: [F-ELEC-5.AC5, F-ELEC-5.AC6]
maturity: draft
hash: b73fb2b89f08
pins: [definition@0.2.0]
---

E1: From board | the controls under the picked shell | a list: D-pad, A, B, X, Y, Start, Select, stick
E2: Clearance | cap size + 0.4 mm | a value field; changes the preview live
E3: Chamfer | 0.6 mm | a value field
E4: Stack-up section | the control picked in E1 | switch, cap and opening in section, with their sizes and "Cap stands 1.2 mm above the case"
E5: Stick travel | the stick's opening | "Full travel" with a green tick, or the angle at which it touches
E6: Preview | all openings on the shell | dashed
S1: state no cap size: the control has no cap in the library → "Type the cap size." on its row
S2: state cap below the surface: → amber "The cap is 0.3 mm below the case. Use a taller cap or a thinner shell."
S3: state openings touch: less than 0.8 mm of wall between two openings → both rows are amber with the distance
I1: entry: Cutout ▸ From board, then pick a shell
I2: exit: OK adds one Cutout feature that follows the controls
A1: the section's sizes are also given as text
<!-- file: prose.md -->
This dialog cuts an opening for every button and stick on a board. A live section shows how the switch, the cap and the opening stack up.
