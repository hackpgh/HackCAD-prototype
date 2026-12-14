---
id: SCR-ELEC-01
title: Breadboard view
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-21#p3, SRC-21#p4, SRC-21#p5, SRC-21#p6, SRC-21#p7, SRC-28#p10, SRC-28#p11, SRC-28#p12, SRC-16#p30]
serves: [F-ELEC-3, F-ELEC-4 (E10)]
satisfies: [F-ELEC-3.AC2, F-ELEC-3.AC3, F-ELEC-3.AC4, F-ELEC-3.AC5, F-ELEC-3.AC7, F-ELEC-3.AC9, F-ELEC-3.AC13]
maturity: draft
hash: f0f33e50b6cc
pins: [definition@0.2.0]
---

E1: View switcher | Board · Breadboard · Schematic | top left of the viewport; the current view is filled; Split shows any two side by side
E2: Proto board | the layout's type and size | holes drawn at their real 0.1 in pitch with column numbers and row letters; rails marked + and −
E3: Hole glow | the holes under the part being dragged | green ring and a tick for a good hole, red ring and a cross for a bad one
E4: Part ghost | the part being dragged | turns red with one line at the pointer when the drop is not allowed, for example "Both leads of R1 are in column 18, so it does nothing."
E5: Joined holes | the hole under the pointer | every hole joined to it lights up, and a tooltip reads "Column 19, rows f–j: LDR1 leg, R2 leg", with the net name if it has one
E6: Placement panel | the selected part | value (for example 220 Ω), span ("R1 · 4 holes"), the holes used, and for a new part "All 30 legs land in free holes"
E7: Parts to place | parts in the netlist that are not on this layout | pick a part, then click a hole; the list empties as parts land
E8: Wires panel | the netlist's connections | one row per connection still to make, ticked when made; the next one is marked; heading "Wires × 2 · 7 to go"
E9: Wire style | "Flat jumper" or "Flexible" | applies to the next wire; flat wires lie straight and show their length in inches
E10: Promote | "Milled board", "Perfboard" | opens DLG-ELEC-02
E11: Next connection | the first connection still to make | while the Wire tool is on, its two strips turn blue with a dashed line between them
E12: Wire, Bridge, Cut strip tools | Electronics toolbar | Bridge is shown for perfboard and bus-pattern boards, Cut strip for stripboard
E13: Underside | a toggle beside the view switcher | shows the board turned over, labelled "Underside (flipped on X)", with top parts as ghosts
E14: Status block | unmade connections of this layout | lower right; reads "7 unmade", then "0 unmade" when the layout is complete
E15: Export circuit | — | in the view's menu; saves the circuit as a `.json` file for HackBench
S1: state empty: no parts on the layout → "Drag a part from the Parts shelf onto the holes."
S2: state no connections yet: the netlist has no connections → the Wires panel reads "No connections yet. Draw a wire, paste a pin list, or choose a pin map."
S3: state complete: no connection left → the Wires panel reads "Every connection is made." with a green tick
S4: state extra wire: a wire joins pins that the netlist does not → the wire has a red outline and the marker "Extra connection"
S5: state two named nets: a wire would join 5V and GND → the wire is not added, and the hint bar reads "This wire would join 5V and GND. Nothing was added."
S6: state rail without a name: a part uses a rail that has no net → the rail shows "+ (no net)"
I1: entry: adding a proto board, double-clicking "Breadboard layout" in the tree, or Breadboard in the switcher
I2: drag a part from the library or pick it in Parts to place; release or click to drop it; R turns it by 90°
I3: drag a lead of a two-lead part to another hole within its reach to stretch it
I4: W starts the Wire tool; click a hole, optional holes to bend at, then the last hole; the next connection then lights up; Tab skips to the following one; Esc stops
I5: with Bridge, click between two pads to join them and again to part them; drag over a row of pads for a solder trail
I6: with Cut strip, click a hole to cut the strip there and again to restore it
I7: Delete on a wire removes the wire; its connection shows as a dashed line again, and the hint bar offers "Remove the connection too"
I8: right-click a connection ▸ Remove connection takes it out of the netlist
A1: arrow keys move a hole cursor one hole at a time; Enter picks or places; the hole, its net and its parts are announced
A2: every glow and marker has a shape as well as a colour (tick, cross, dash, hatch)
<!-- file: prose.md -->
The breadboard view is where a circuit is planned and tested. It draws the same holes and strips the member has on the bench, and it is also used for perfboard, stripboard and bus-pattern boards.
