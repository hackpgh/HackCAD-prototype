---
id: SCR-ELEC-03
title: Schematic view
status: active
version: pending
rev: 2
area: ELEC
source: [SRC-21#p8, SRC-28#p12, SRC-28#p15]
serves: [F-ELEC-3]
satisfies: [F-ELEC-3.AC6, F-ELEC-3.AC7, F-ELEC-3.AC11, F-ELEC-3.AC12]
maturity: draft
hash: 7cb08b433b18
pins: [definition@0.12.4]
refs: [SCR-ELEC-01]
---

E1: View switcher | Board · Breadboard · Schematic | as in SCR-ELEC-01
E2: Symbols | one per part in the netlist | ANSI symbols, with designator and value and the names of the pins that need one; IEC symbols when the project asks for it are not built yet (#133)
E3: Nets | the netlist | lines with a dot where three or more ends meet, and none where lines only cross; a supply, a ground and a long run have the name of the net at every pin instead of lines
E4: Symbol style | "ANSI", "IEC" | in the view's menu; kept with the project. Not built yet (#133)
E5: Tidy layout | — | lays out every symbol again after "This moves symbols you placed." is confirmed. Not built yet (#133)
E6: Read-only note | — | "Read-only in this version. Change connections on the breadboard or board."
S1: state empty: the netlist has no parts → "Nothing to draw yet. Add a part on a breadboard or board."
S2: state part without a symbol: the library part has none → a box with its pin names
S3: state selected: the part or net is highlighted here, in the other views and in the tree, and the panel Circuit lists each pin with its net and the holes of the part
S4: state too large: the circuit has more pins than can be drawn → a sentence says so in place of the drawing
I1: entry: Schematic in the switcher, or Netlist in the tree, by a double-click, Enter or "Open schematic" in its menu
I2: drag a symbol to tidy the drawing; its lines follow; undo works. Not built yet (#133); dragging moves the paper, and the wheel zooms
I3: clicking a symbol or net selects it in every view, and Esc selects nothing; Split shows the schematic beside the board or breadboard
I4: trying to draw, delete or reconnect a line shows E6 in the hint bar
A1: Tab steps through symbols in reading order and announces designator, value and nets; Shift+Tab goes back, and after the last symbol the focus leaves the drawing
