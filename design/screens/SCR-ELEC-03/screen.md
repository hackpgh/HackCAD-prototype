---
id: SCR-ELEC-03
title: Schematic view
status: active
version: pending
rev: 4
area: ELEC
source: [SRC-21#p8, SRC-28#p12, SRC-28#p15]
serves: [F-ELEC-3]
satisfies: [F-ELEC-3.AC6, F-ELEC-3.AC7, F-ELEC-3.AC11, F-ELEC-3.AC12]
maturity: draft
hash: e678b5077902
pins: [definition@0.12.4]
refs: [SCR-ELEC-01]
---

E1: View switcher | Board · Breadboard · Schematic | as in SCR-ELEC-01
E2: Symbols | one per part in the netlist | ANSI or IEC symbols, as E4 has it, with designator and value and the names of the pins that need one; a controller is a box with its pins in groups: power, ground, analog, digital and bus
E3: Nets | the netlist | lines with a dot where three or more ends meet, and none where lines only cross; a supply, a ground and a long run have the name of the net at every pin instead of lines
E4: Symbol style | "ANSI", "IEC" | a list after the word "Symbols" in the strip of the view; kept with the project, and a new project starts with ANSI
E5: Tidy layout | — | a button in the strip of the view; lays out every symbol again after "This moves symbols you placed." is confirmed with "Tidy layout"; "Keep them" leaves all as it is; one undo brings the old places back
E6: Read-only note | — | "Read-only in this version. Change connections on the breadboard or board."
S1: state empty: the netlist has no parts → "Nothing to draw yet. Add a part on a breadboard or board."
S2: state part without a symbol: the library part has none → a box with its pin names
S3: state selected: the part or net is highlighted here, in the other views and in the tree, and the panel Circuit lists each pin with its net and the holes of the part
S4: state too large: the circuit has more pins than can be drawn → a sentence says so in place of the drawing
S5: state too many to tidy: the circuit has more than 500 parts → the symbols after the 500th stand in rows below the others, with the names of their nets in place of lines, and no symbol can be moved; a sentence says so when it is tried
I1: entry: Schematic in the switcher, or Netlist in the tree, by a double-click, Enter or "Open schematic" in its menu
I2: drag a symbol to tidy the drawing; it moves in steps of 2.54 mm, dashed lines show how its pins stay joined, and its lines are drawn anew where it is dropped. The arrow keys move the selected symbol by one step, with Shift by five, and R turns it. Where there is no room it goes back, and the message names what needs the room. Esc lets go, undo works, and the circuit is never changed; dragging beside a symbol moves the paper, and the wheel zooms
I3: clicking a symbol or net selects it in every view, and Esc selects nothing; Split shows the schematic beside the board or breadboard
I4: trying to draw, delete or reconnect a line shows E6 in the hint bar
A1: Tab steps through symbols in reading order and announces designator, value and nets; Shift+Tab goes back, and after the last symbol the focus leaves the drawing
