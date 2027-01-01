---
id: SCR-ELEC-02
title: Board view
status: active
version: pending
rev: 11
area: ELEC
source: [SRC-19#p6, SRC-19#p7, SRC-19#p8, SRC-19#p10, SRC-19#p11, SRC-19#p25, SRC-21#p10, SRC-21#p12, SRC-28#p14, SRC-28#p19, SRC-16#p26]
serves: [F-ELEC-2, F-ELEC-4 (E9 E10 E11 I7 S5 S6), F-ELEC-5 (E12 E13 I9)]
satisfies: [F-ELEC-2.AC1, F-ELEC-2.AC2, F-ELEC-2.AC3, F-ELEC-2.AC4, F-ELEC-2.AC5, F-ELEC-2.AC6, F-ELEC-2.AC7, F-ELEC-2.AC8, F-ELEC-2.AC9, F-ELEC-2.AC10, F-ELEC-2.AC11, F-ELEC-2.AC12, F-ELEC-4.AC7, F-ELEC-4.AC9, F-ELEC-5.AC7, F-ELEC-5.AC8, F-ELEC-5.AC9]
maturity: draft
hash: 9199a720a518
pins: [definition@0.12.4]
refs: [DLG-ELEC-01, SCR-ELEC-01, SCR-ELEC-04, SCR-ELEC-05]
---

E1: View switcher | Board · Breadboard · Schematic | as in SCR-ELEC-01; without a milled board the view reads "There is no circuit board to mill yet." with the button "Add board"
E2: Outline fields | outline (a rectangle, or a sketch of the project), width, height, corner radius and thickness; "Add hole" and "Keep-out area" | typed while the outline is dragged, and a typed value stays while the drag goes on; Tab moves to the next field; a new board starts with 100 × 60 mm and 3 mm corners
E3: Layers | 1 or 2 copper layers | "1 (single-sided)" or "2 (double-sided)"
E4: Layers | "Top copper", "Bottom copper", "Other side", "Silkscreen", "Drill" | the pressed copper layer is the one that is drawn on: it is on top and cannot be hidden, and X swaps the two; Other side shows or hides the copper of the other side; a board with one copper layer has it on the bottom, and Top copper then offers a second layer; Fit beside them shows the whole board
E5: Part panel | the selected part | X, Y, Rotation, Side (Top, Bottom), Height and Take off the board; X and Y are measured from the board's centre to the middle of the part, for a control to the middle of its shaft or lever
E6: Rules | width and clearance from the bit | two fields, below them "From the 30° V-bit at 0.1 mm" and "Change bit" with the kind, angle, tip or diameter and depth of the bit; a smaller value is refused with the smallest allowed, which a button takes
E7: Route panel | the selected trace, via or keep-out area, the net that is lit, or the traces that are drawn next | its net, Assist, Width, Layer on a two-layer board, Lock, Delete, and Via while drawing; for a net that is only lit its name and Assist; while a way is looked for, Assist reads Stop
E8: Design check result | the last check, with Tidy routing beside Design check | "0 errors · 0 unrouted", or a list; clicking a row zooms to the place and offers what repairs it; a line below says that emergency stops, batteries, cables and modules are checked with the board closed
E9: Airwires | connections not yet made | dashed blue lines from pad to pad, on the paper
E10: Auto layout | "Whole board", "Selected parts" | runs the layout and opens SCR-ELEC-05. Not built yet (#131)
E11: Overlap mark | traces of different nets that touch or come too close | red hatching over the overlap, with the fix chip of SCR-ELEC-05 beside it. Not built yet (#132)
E12: Case outline ghost | the case, or a line 10 mm outside the board while there is no case | violet dashed outline labelled REF around the board, seen from above; not selectable, not exported and not seen by the design check, and a sketch chosen in the list is drawn inside it in the same way. The case is the body of the tool Enclosure, a body with openings of the tool Cutout for this board, and a drawn body that covers at least a third of the board in plan
E13: Drive chip | a part that took its place from an opening, and a part that an opening follows | "Case → Part" or "Part → Case" beside the part, when the board is large enough on the screen; clicking the arrow swaps the direction. An opening that the tool Cutout made for a part follows that part always and has no chip
E14: Make jumper, Make trace | the selected trace, airwire or jumper | one button in the strip of the view, which reads Make trace while a jumper is selected, and the right-click menu; J is the shortcut for Make jumper; also offered where the design check lists an open connection or a trace at fault. An overlap is a selection of its own with #132
E15: Jumper panel | the selected jumper | "J1 jumper", length in inches, such as 0.2 in, pad and drill size, and "Use 0 Ω resistor", or Use a wire for a resistor; "Make trace" and "Delete"
E16: Board to 3D | at the right of the view switcher | shows the board as a solid with component bodies, and lists parts without a known height
E17: Mill this board | the board and its milling job | in the panel, below the design check: makes the milling job and opens the CAM tab with it; while the design check has errors it stays here and lists them, and with open connections it asks first, with "Mill it with open connections"; without exactly one machine that is marked for circuit boards it asks for the machine; once there is a job that fits the board it reads "Go to the milling job"; below it a list of what the job does not make, each with its place
E18: Gap marks | gaps the bit of the job cannot cut | an amber ring around each on the board with "0.28 mm gap, the bit needs 0.4 mm"; the same gaps as a list in the panel, where a click goes to the place, and Choose a finer bit, which opens the isolation on the CAM tab. At most eight rings have their words on the board, the list has all
E19: Connections made | connections made of the total | "9 / 10" in the panel of the board
E20: KiCad suggestion | boards over 50 connections | "This board has 64 connections. KiCad is a better tool for it." with Link a KiCad file and Not now, in the panel; Not now is kept with the board. Link a KiCad file opens DLG-ELEC-01 with that card picked; the board that is drawn stays
E21: Show as reference | "Case outline", "No outline", or the case with one of the sketches | a list beside Fit; it only changes what is shown over the board
S1: state new board: no outline yet → millimetre grid and the hint "Drag a rectangle from the centre, or type the size", with OK and Cancel below the fields
S2: state no bit chosen: the project has no machine and bit → the rules read 0.6 mm and 0.4 mm with "Not checked against a bit" and "Choose bit"
S3: state all routed and no errors: → green tick and "0 errors · 0 unrouted"
S4: state assist failed: no path for the net → nothing changes, and the hint bar names the nets in the way: "No room for SDA. 5V and GND are in the way." with Unlock them and try again where the traces in the way are locked, Use 2 layers on a board with one copper layer, and Make jumper. No jumper up to 2.0 in either: the reason is given and the board stays as it was
S5: state dragging a part: its traces stretch; after a pause they are re-routed and the old place of the part stays as a faint ghost. As built the traces stay where they are; stretching and re-routing are not built yet (#132)
S6: state overlap open: Mill this board is disabled, with "Clear 1 overlap first.". Not built yet (#132)
S7: state linked board: the board comes from KiCad → every editing tool is disabled, and the panel of SCR-ELEC-04 is shown; Board, Design check and Board to 3D stay enabled
S8: state part without height: after Board to 3D → "2 parts have no height: C3, J2. Type a height."
S9: state job out of date: the board changed after its milling job was made → Mill this board reads Update job, with "The milling job is older than the board. Update the job first."
S10: state extra copper: a trace or a via joins pins that the netlist keeps apart → it has a red outline and the marker "Extra connection"; nothing is removed
I1: entry: Board in the switcher, a board in the tree or its step, promotion, or Board, Place part, Route and Design check in the toolbar; a tool that is not of the board shows the model again
I2: drag parts from the library, or click one that is not on the board yet; dashed guides appear when centres line up with another part within 0.5 mm; a connector within 3 mm of the outline turns outward and snaps to it
I3: F puts the selected part on the other side; R turns it by 90°, also before it is put down
I4: with Route, click a pad, click to bend, and finish on a pad; Shift keeps to 45°, Backspace takes the last bend back, Esc gives the trace up; V drops a via on a two-layer board; a pad of another net is refused with the reason, and one that no net joins offers "Connect and finish"
I5: Assist routes the selected net; clicking a bend afterwards lets the member move it. It goes round locked traces, and a trace drawn by hand is locked; unlocked traces of other nets make room. A search that lasts longer says so and can be ended with Stop or Esc; a part that is not on the board yet is named, and its connection stays open
I6: drag a trace segment or a bend to move it, a double-click adds a bend; right-click a net ▸ Delete and re-route, Lock, Add a via here or Delete; Tidy routing re-routes every trace that is not locked, where that makes them shorter
I7: dragging a part never blocks; releasing it keeps the new place
I8: J turns the selection into a jumper, drawn as a dashed arc with its name; right-click a jumper ▸ Make trace turns it back, or keeps it and names the nets in the way. With a net lit, right-click an empty place ▸ Add jumper for the net here, to the right or upwards, with its length
I9: with a part selected, Place from case, then click a screen window or button hole in the case: the openings on the side of the part light up, Tab and Enter pick one with the keys, and without a part selected the first click picks it. A round opening takes the part by its centre, another by the middle of its outline. Dragging a part that follows the case moves nothing and offers Let go of the case; a pair that would depend on each other is refused with both names; when an opening is no longer found the part stays and the panel offers to pick again
I10: a sketch that lies parallel to the board can be shown as a reference over it with Show as reference; the choice is not kept with the project. The outline of a single face is not offered
A1: arrow keys move the selected part or hole by one millimetre (0.1 mm with Shift) and Tab goes to the next item; the position is announced
A2: overlaps and errors are listed as text in the Design check panel as well as drawn
