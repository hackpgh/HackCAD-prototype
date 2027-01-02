---
id: SCR-ELEC-01
title: Breadboard view
status: active
version: pending
rev: 11
area: ELEC
source: [SRC-21#p3, SRC-21#p4, SRC-21#p5, SRC-21#p6, SRC-21#p7, SRC-28#p10, SRC-28#p11, SRC-28#p12, SRC-16#p30]
serves: [F-ELEC-3, F-ELEC-4 (E10)]
satisfies: [F-ELEC-3.AC2, F-ELEC-3.AC3, F-ELEC-3.AC4, F-ELEC-3.AC5, F-ELEC-3.AC7, F-ELEC-3.AC9, F-ELEC-3.AC13]
maturity: draft
hash: e45bca2ee2c2
pins: [definition@0.12.4]
refs: [DLG-ELEC-02]
---

E1: View switcher | Board · Breadboard · Schematic | top left of the viewport; the current view is filled, and a click shows that view alone, with the board of its kind that was open last; "Split" shows a second view beside it; over each view stand its name and a line that says what it is for
E2: Proto board | the layout's type and size | the board from above with column 1 at the left, its holes at their real 0.1 in pitch, with column numbers and row letters; a breadboard and a bus-pattern board have row j at the top and row a at the bottom, as on the bench, and rails marked + and − with their net; perfboard and stripboard have row a at the top
E3: Hole glow | the holes under the part being dragged | green ring and a tick for a good hole, red ring and a cross for a bad one
E4: Part ghost | the part being dragged | a dashed outline over its holes; turns red with one line at the pointer when the drop is not allowed, for example "Both leads of R1 are in column 18, so it does nothing."
E5: Joined holes | the hole under the pointer | every hole joined to it opens as a larger light square on one outlined band that runs through them, and a tooltip reads "Column 19, rows f–j: LDR1 leg, R2 leg · A0", with the net name at the end if it has one, or "free" when nothing is in them
E6: Placement panel | the selected part | value (for example 220 Ω), span ("R1 · 4 holes"), the hole of each leg of a two-legged part, which can be typed, or the holes used, "Turn 90°" and "Take off the board"; above them "Both legs land in free holes", or for a larger part how many of its legs do, as in All 30 legs land in free holes
E7: Parts to place | parts in the netlist that are not on this layout | heading "Not on the board yet"; pick a part, then click a hole; the list empties as parts land
E8: Wires panel | the netlist's connections | heading "Wires × 2 · 7 to go"; one row per connection, such as "D2: U1 to S1": ✓ in front of one that is made, ▸ and bold for the next one, ○ for the others; a click on one still to make makes it the next; under the list "Remove connection" for the picked row; a wire selected on the board is named with its length above "Delete the wire"
E9: Wire style | "Flat jumper" or "Flexible" | applies to the next wire; flat wires lie straight, and a selected one shows its length in inches; flexible wires arch over the board
E10: Promote | "Milled board", "Perfboard" | a menu in the strip of the view, for boards with holes that are drawn here; opens DLG-ELEC-02
E11: Next connection | the first connection still to make | while the Wire tool is on, its two strips turn blue with a dashed line between them
E12: Wire, Bridge, Cut strip tools | — | small buttons in the strip of the view, in the toolbar as Route and on the key W for Wire; Bridge is shown for perfboard and bus-pattern boards, Cut strip for stripboard
E13: Underside | a toggle beside these tools | shown for perfboard, stripboard and bus-pattern boards; shows the board turned over, labelled "Underside (flipped on X)", with column 1 at the right, readable words and the parts of the top as ghosts
E14: Status block | unmade connections of this layout | lower right; reads "7 unmade", then "0 unmade" when the layout is complete
E15: Export circuit | — | in the menu of the view (right-click), in the File menu and in the search of an electronics project; saves the circuit as a `.json` file for HackBench; grey, with "The circuit has no parts yet.", while the netlist has no parts
E16: Back to 3D | — | at the right of the view switcher; closes the views of the circuit and shows the model again; the board stays in the model tree
E17: Power rails | the nets of the circuit | heading "Power rails" with a list of nets for each rail, "no net" first; shown for a breadboard with rails and for a bus-pattern board, also while no part is selected
E18: Delete this board | — | takes the layout away; its parts stay in the circuit
E19: Draw a breadboard | the circuit | a button beside the view switcher while the view Breadboard shows a board with holes. Over a proto board it reads "Show as breadboard" and opens the breadboard of the project, or makes one when there is none. Over a breadboard it reads "Draw again…" and asks first: "Draw this breadboard again? The parts and wires on it are replaced, also those you placed or moved. Undo brings them back." with "Draw again" and "Keep it"
E20: Not shown here | the parts of the circuit that cannot stand on a breadboard | heading "Not shown here" in the properties; one line for each part with the reason, for example "J1 is soldered onto the surface of a board and has no legs for holes."; gone when every part has a place
S1: state empty: no parts on the layout → "Drag a part from the Parts shelf onto the holes."
S2: state no connections yet: the netlist has no connections → the Wires panel reads "No connections yet. Draw a wire, paste a pin list, or choose a pin map."
S3: state complete: no connection left → the Wires panel reads "Every connection is made." with a green tick
S4: state extra wire: a wire, a bridge or a strip joins pins that the netlist keeps apart → the wire has a red outline and the marker "Extra connection", and the Wires panel gives the reason, for example "The wire at a5 joins D2 and GND, which the circuit keeps apart."
S5: state two named nets: a wire would join 5V and GND → the wire is not added, and the message under the board reads "This wire would join 5V and GND. Nothing was changed."
S6: state rail without a name: a rail has no net → the rail shows "+ (no net)", and Power rails in the panel offers the nets of the circuit
S7: state not for milling: Design check is started while a board with holes is shown → "The design check is for boards that are milled. The holes of this board join its parts.", with a button that opens the milled board when the project has one
S8: state new in the circuit: a wire, solder or a mended strip joined pins that the circuit did not connect → the message under the board reads, for example, "The circuit now joins U1.D2 and U1.D3, which it did not before." with the button "Undo"
S9: state no breadboard: Breadboard is chosen and the project has none → "There is no breadboard or proto board yet." with the button "Add board", and, when the circuit has parts, "Show as breadboard", which draws one from the circuit
S10: state two boards: a board stands beside this one → the tools change one of them, and "Edit here" over the other makes that one the board to change
S11: state selected in another view: a part, net or connection was clicked in any view → it lights up in every open view and in the tree, and the panel Circuit lists its connections and its places; a part that this board does not have reads, for example, "Breadboard: D1 is not on this board"
S12: state drawn from the circuit: a breadboard was made by E19 → the message under the board reads "This breadboard is yours to change. It does not follow later changes of the circuit board.", and adds which parts are not shown and how many connections are still open
S13: state working it out: a large circuit takes time → the message under the board reads "Finding a place for every part and wire…" with "Stop", Esc stops too, the window stays usable, and nothing has changed after a stop
I1: entry: adding a proto board, double-clicking "Breadboard layout" in the tree or pressing Enter on it, Place part, or Breadboard in the switcher; with more than one board the list in the strip of the view changes between them
I2: drag a part from the library or pick it in Parts to place; release or click to drop it; R turns it by 90°; a part that sits is dragged to other holes, and Delete takes it off the board
I3: drag a lead of a two-lead part to another hole within its reach to stretch it
I4: W starts the Wire tool; click a hole, with Shift+click the holes to bend at, then the last hole; Backspace takes a bend back; the next connection then lights up; Tab skips to the following one and Shift+Tab goes back; Esc stops
I5: with Bridge, click between two pads to join them and again to part them; drag over a row of pads for a solder trail
I6: with Cut strip, click a free hole to cut the strip there and again to restore it
I7: Delete on a wire removes the wire; its connection shows as a dashed line again, and the message under the board offers "Remove the connection too"
I8: right-click a connection ▸ Remove connection, or the button under the list, takes it out of the netlist; a wire that made it stays and is then an extra one
A1: arrow keys move a hole cursor one hole at a time; Enter picks or places, starts and ends a wire, solders or cuts, R turns; the hole, its net and its parts are announced
A2: every glow and marker has a shape as well as a colour (tick, cross, band, dash, hatch)
