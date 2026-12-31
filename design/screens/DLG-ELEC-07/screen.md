---
id: DLG-ELEC-07
title: Reference board
status: active
version: pending
rev: 2
area: ELEC
source: [SRC-23#p13, SRC-15#p23, SRC-18#p38]
serves: [F-ELEC-9 (E1 E2 E3 E4 I2), F-ELEC-7 (E5 E6 E7 E8 S2 S3 I3)]
satisfies: [F-ELEC-9.AC4, F-ELEC-9.AC5, F-ELEC-7.AC7]
maturity: draft
hash: e9190095a036
pins: [definition@0.12.4]
---

E1: Size | length, width, thickness | any unit; what was typed is kept ("100 mm" in an inch project)
E2: Mounting holes | "None" to start, "4 in a rectangle" with spacing in both directions, or "At measured places" with one row per hole, and the diameter | four holes are centred on the board; they become rows of measured places, where each can be moved
E3: Ports | one row per port | added by clicking a board edge or with a button; name, edge, place along the edge, width, height and height above the board
E4: Tallest part | above and below the board | used for the space that the board needs; not drawn as a body
E5: Photo | `.jpg`, `.png`, `.heic` | a page of its own: "Take the photo from straight above, with a ruler beside the board." Not built yet (#124)
E6: Ruler line | two points on the ruler and the length between them | sets the scale. Not built yet (#124)
E7: Trace tools | outline, hole, port | drawn over the photo; each stays editable. Not built yet (#124)
E8: True size | the board's measured length | corrects the scale: "You traced 98.6 mm. Type the real length." Not built yet (#124)
S1: state hole off the board: → a sentence names the hole and its place, such as "Hole 1 is outside the board", and OK is disabled
S2: state no scale yet: → trace tools are disabled with "Mark the ruler first." Not built yet (#124)
S3: state ruler and true size disagree by more than 3%: → "The photo may be tilted. Check the ruler line." ; the typed size is used. Not built yet (#124)
I1: entry: Insert part ▸ Reference board, or Add board ▸ Reference board
I2: exit: OK adds the board with the mode chip Reference
I3: exit: the photo is not kept in the project unless "Keep the photo" is ticked. Not built yet (#124)
A1: ports can be added from a list (edge and distance) without clicking in the view
