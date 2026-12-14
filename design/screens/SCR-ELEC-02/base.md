---
id: SCR-ELEC-02
title: Board view
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-19#p6, SRC-19#p7, SRC-19#p8, SRC-19#p10, SRC-19#p11, SRC-19#p25, SRC-21#p10, SRC-21#p12, SRC-28#p14, SRC-28#p19, SRC-16#p26]
serves: [F-ELEC-2, F-ELEC-4 (E9 E10 E11 I7 S5 S6), F-ELEC-5 (E12 E13 I9)]
satisfies: [F-ELEC-2.AC1, F-ELEC-2.AC2, F-ELEC-2.AC3, F-ELEC-2.AC4, F-ELEC-2.AC5, F-ELEC-2.AC6, F-ELEC-2.AC7, F-ELEC-2.AC8, F-ELEC-2.AC9, F-ELEC-2.AC10, F-ELEC-2.AC11, F-ELEC-2.AC12, F-ELEC-4.AC7, F-ELEC-4.AC9, F-ELEC-5.AC7, F-ELEC-5.AC8, F-ELEC-5.AC9]
maturity: draft
hash: 7f4a29f4b342
pins: [definition@0.2.0]
---

E1: View switcher | Board · Breadboard · Schematic | as in SCR-ELEC-01
E2: Outline fields | width, height and corner radius | typed while the outline is dragged; Tab moves to the next field
E3: Layers | 1 or 2 copper layers | "1 (single-sided)" or "2 (double-sided)"
E4: Layer switch | Top copper, Bottom copper, Silkscreen, Drill | shows or hides a layer; the active copper layer is drawn on top, and X swaps top and bottom
E5: Part panel | the selected part | X, Y, Rotation and Side (Top, Bottom); X and Y are measured from the board's centre
E6: Rules | width and clearance from the bit | "Width 0.6 mm", "Clearance 0.4 mm", with "From the 30° V-bit at 0.1 mm"; a smaller value is refused with the smallest allowed
E7: Route panel | the selected net | its connections, Assist, Lock trace, Via, and Width
E8: Design check result | the last check | "0 errors · 0 unrouted", or a list; clicking a row zooms to the place
E9: Airwires | connections not yet made | dashed blue lines
E10: Auto layout | "Whole board", "Selected parts" | runs the layout and opens SCR-ELEC-05
E11: Overlap mark | traces of different nets that touch or come too close | red hatching over the overlap, with the fix chip of SCR-ELEC-05 beside it
E12: Case outline ghost | the case, or the template's case if there is none yet | violet dashed outline labelled REF around the board; not selectable for editing
E13: Drive chip | parts positioned from or driving the case | "Case → Part" or "Part → Case"; clicking the arrow swaps the direction
E14: Make jumper, Make trace | the selected trace, airwire, overlap or jumper | in the toolbar and the right-click menu; J is the shortcut for Make jumper
E15: Jumper panel | the selected jumper | length in inches ("0.3 in"), pad and drill size, and "Use 0 Ω resistor"
E16: Board to 3D | — | makes the board a solid with component bodies and lists parts without a known height
E17: Mill this board | — | opens the CAM tab with the job created; if the check finds errors it stays here and lists them
E18: Gap marks | gaps the bit cannot cut | amber outline with "0.28 mm gap, the bit needs 0.40 mm", and Choose a finer bit
E19: Connections row in the tree | connections made of the total | "Connections 9 / 10"; trace segments are listed only when the row is expanded
E20: KiCad suggestion | boards over 50 connections | "This board has 64 connections. KiCad is a better tool for it." with Link a KiCad file and Not now
S1: state new board: no outline yet → millimetre grid and the hint "Drag a rectangle from the centre, or type the size."
S2: state no bit chosen: the project has no machine and bit → the rules read "0.6 / 0.4 mm · not checked against a bit" with Choose bit
S3: state all routed and no errors: → green tick and "0 errors · 0 unrouted"
S4: state assist failed: no path for the net → nothing changes, and the hint bar names the nets in the way: "No room for SDA. 5V and GND are in the way." with Make jumper
S5: state dragging a part: its traces stretch; after a pause they are re-routed and the old place of the part stays as a faint ghost
S6: state overlap open: Mill this board is disabled, with "Clear 1 overlap first."
S7: state linked board: the board comes from KiCad → every editing tool is disabled, and the panel of SCR-ELEC-04 is shown
S8: state part without height: after Board to 3D → "2 parts have no height: C3, J2. Type a height."
S9: state job out of date: the board changed after its milling job was made → Mill this board reads Update job, with "The milling job is older than the board."
I1: entry: Board in the switcher, a board in the tree, promotion, or Add board
I2: drag parts from the library; dashed guides appear when centres line up with another part; a connector within 3 mm of the outline snaps to it
I3: F puts the selected part on the other side; R turns it by 90°
I4: with Route, click a pad, click to bend, and finish on a pad; V drops a via on a two-layer board
I5: Assist routes the selected net; clicking a bend afterwards lets the member move it
I6: drag a trace segment to move it; right-click a net ▸ Delete and re-route, or Lock trace; Tidy routing re-routes every trace that is not locked
I7: dragging a part never blocks; releasing it keeps the new place
I8: J turns the selection into a jumper; right-click a jumper ▸ Make trace turns it back
I9: with a part selected, Place from case, then click a screen window or button hole in the case
I10: any sketch or face outline can be shown as a reference over the board with Show as reference
A1: arrow keys move the selected part by one grid step (0.1 mm with Shift); its position is announced
A2: overlaps and errors are listed as text in the Design check panel as well as drawn
<!-- file: prose.md -->
The board view is where a one- or two-layer board is drawn, routed and checked. The same view shows boards linked from KiCad, with editing turned off.
