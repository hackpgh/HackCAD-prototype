---
id: SCR-ELEC-03
title: Schematic view
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-21#p8, SRC-28#p12, SRC-28#p15]
serves: [F-ELEC-3]
satisfies: [F-ELEC-3.AC6, F-ELEC-3.AC7, F-ELEC-3.AC11, F-ELEC-3.AC12]
maturity: draft
hash: 216a8774d6f3
pins: [definition@0.2.0]
---

E1: View switcher | Board · Breadboard · Schematic | as in SCR-ELEC-01
E2: Symbols | one per part in the netlist | ANSI symbols by default, with designator and value; IEC when the project asks for it
E3: Nets | the netlist | lines with a dot where three or more connections meet; long runs are replaced by net labels; power is at the top and ground at the bottom
E4: Symbol style | "ANSI", "IEC" | in the view's menu; kept with the project
E5: Tidy layout | — | lays out every symbol again after "This moves symbols you placed." is confirmed
E6: Read-only note | — | "Read-only in this version. Change connections on the breadboard or board."
S1: state empty: the netlist has no parts → "Nothing to draw yet. Add a part on a breadboard or board."
S2: state part without a symbol: the library part has none → a box with its pin names
S3: state selected: the part or net is highlighted here, in the other views and in the tree
I1: entry: Schematic in the switcher, or Netlist in the tree
I2: drag a symbol to tidy the drawing; its lines follow; undo works
I3: clicking a symbol or net selects it in every view; Split shows the schematic beside the board or breadboard
I4: trying to draw, delete or reconnect a line shows E6 in the hint bar
A1: Tab steps through symbols in reading order and announces designator, value and nets
<!-- file: prose.md -->
The schematic shows the circuit with standard symbols, for checking against a datasheet or showing to someone. It is drawn from the netlist and is read-only in version 1; symbols can be moved to tidy it.
