---
id: DLG-ELEC-07
title: Reference board
status: active
version: pending
rev: 3
area: ELEC
source: [SRC-23#p13, SRC-15#p23, SRC-18#p38]
serves: [F-ELEC-9 (E1 E2 E3 E4 I2), F-ELEC-7 (E5 E6 E7 E8 E9 S2 S3 S4 I3 A2)]
satisfies: [F-ELEC-9.AC4, F-ELEC-9.AC5, F-ELEC-7.AC7]
maturity: draft
hash: 463d20ef9429
pins: [definition@0.12.4]
---

E1: Size | length, width, thickness | any unit; what was typed is kept ("100 mm" in an inch project)
E2: Mounting holes | "None" to start, "4 in a rectangle" with spacing in both directions, or "At measured places" with one row per hole, and the diameter | four holes are centred on the board; they become rows of measured places, where each can be moved
E3: Ports | one row per port | added by clicking a board edge or with a button; name, edge, place along the edge, width, height and height above the board
E4: Tallest part | above and below the board | used for the space that the board needs; not drawn as a body
E5: Photo | `.jpg`, `.png`, and `.heic` on a Mac | the large area of the window Board from a photo; while it is empty: "Take the photo from straight above, with a ruler beside the board."; below it "Open photo…", the name of the file, "Zoom out", "Zoom in" and "Whole photo"; the wheel zooms too, and dragging with another mouse button moves the photo
E6: Ruler line | two points on the ruler and the length between them | sets the scale: drag from one mark of the ruler to another, then type "Length on the ruler"
E7: Trace tools | "Outline", "Hole", "Port" | drawn over the photo; each mark can be dragged, moved with the arrow keys and removed with Delete; the outline is the four corners of the board, a hole is dragged from its middle to its rim, a port is a box around it
E8: True size | the board's measured length | corrects the scale: "You traced 98.6 mm. Type the real length."; everything traced is scaled with it
E9: Board from a photo… | a button at the top of the panel | opens the window with E5 to E8; "Use these measurements" fills in the size, the holes and the ports of the panel, where each number can still be changed, and the heights of ports are typed
S1: state hole off the board: → a sentence names the hole and its place, such as "Hole 1 is outside the board", and OK is disabled
S2: state no scale yet: → trace tools are disabled with "Mark the ruler first."
S3: state ruler and true size disagree by more than 3%: → "The photo may be tilted. Check the ruler line." ; the typed size is used
S4: state photo refused: a damaged or far too large file, or one that is no photo → a sentence says why, and the photo that was open stays; the window can be used while a photo is read
I1: entry: Insert part ▸ Reference board, or Add board ▸ Reference board
I2: exit: OK adds the board with the mode chip Reference
I3: exit: the photo is not kept in the project unless "Keep the photo in the project" is ticked. "It is stored without the place, the date and the camera, which are in most photos.", and without the name of its file
A1: ports can be added from a list (edge and distance) without clicking in the view
A2: marks on the photo are set with Space, moved with the arrow keys, chosen with Page Up and Page Down and removed with Delete
