---
id: DLG-ELEC-07
title: Reference board
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-23#p13, SRC-15#p23, SRC-18#p38]
serves: [F-ELEC-9 (E1 E2 E3 E4 I2), F-ELEC-7 (E5 E6 E7 E8 S2 S3 I3)]
satisfies: [F-ELEC-9.AC4, F-ELEC-9.AC5, F-ELEC-7.AC7]
maturity: draft
hash: fcc4e167a85c
pins: [definition@0.2.0]
---

E1: Size | length, width, thickness | any unit; what was typed is kept ("100 mm" in an inch project)
E2: Mounting holes | number, spacing in both directions, diameter | four holes centred on the board by default; each can be moved
E3: Ports | one row per port | added by clicking a board edge; name, width, height and height above the board
E4: Tallest part | above and below the board | used for the case height
E5: Photo | `.jpg`, `.png`, `.heic` | a page of its own: "Take the photo from straight above, with a ruler beside the board."
E6: Ruler line | two points on the ruler and the length between them | sets the scale
E7: Trace tools | outline, hole, port | drawn over the photo; each stays editable
E8: True size | the board's measured length | corrects the scale: "You traced 98.6 mm. Type the real length."
S1: state hole off the board: → the hole is red with "This hole is outside the board."
S2: state no scale yet: → trace tools are disabled with "Mark the ruler first."
S3: state ruler and true size disagree by more than 3%: → "The photo may be tilted. Check the ruler line." ; the typed size is used
I1: entry: Insert part ▸ Reference board, or Add board ▸ Reference board
I2: exit: OK adds the board with the mode chip Reference
I3: exit: the photo is not kept in the project unless "Keep the photo" is ticked
A1: ports can be added from a list (edge and distance) without clicking in the view
<!-- file: prose.md -->
This dialog describes a board that is not in the library, either by typing its measurements or by tracing a phone photo taken over a ruler.
