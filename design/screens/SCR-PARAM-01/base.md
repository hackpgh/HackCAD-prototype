---
id: SCR-PARAM-01
title: Parameters panel
status: active
version: 0.1.0
rev: 0
area: PARAM
serves: [F-PRM-1, F-PRM-2 (E4 E6 S3 S4)]
satisfies: [F-PRM-1.AC1, F-PRM-1.AC2, F-PRM-1.AC5, F-PRM-2.AC1, F-PRM-2.AC2, F-PRM-2.AC3]
source: [SRC-15#p39, SRC-16#p13, SRC-18#p4, SRC-18#p5, SRC-23#p3, SRC-25#p3, SRC-27#p3]
maturity: draft
hash: 0360aa62d4ca
pins: [definition@0.2.0]
---

E1: + Add button | fixed label | opens an empty row in the selected group with the name field focused
E2: Parameter row | name, value field (SCR-PARAM-02), result in project units, and the number of features that use it | Enter accepts and opens the next row; Tab moves between fields
E3: Yes/no row | a name and a Yes / No switch | created by typing yes or no as the value
E4: Scope headings | Project first, then Part (one heading per part that has its own), Printer, Material and Library parts | collapsible; read-only scopes show a lock
E5: Group headings | named by the member, such as System and Bin | drag a row to another group; a group's menu has Rename, Copy set and Remove group
E6: Where it lives link | on printer and material rows: "From Prusa MK4" | opens the printer profile or the stock
E7: Search field | "Find a parameter" | filters by name
E8: Variants tab | beside Values | opens SCR-PARAM-03
E9: Done button | fixed label | closes the panel
E10: Uses list | on hover or on the count: "Width of Sketch 1, Extrude 2 distance" | a click goes to that use
S1: state empty: no project parameters → "No named values yet · Add your main sizes first, like width or wall" and + Add
S2: state error: a formula cannot be worked out → the row is red with the reason; the last good value stays in force
S3: state read-only: printer or material → grey field with a lock; the hover text names where to change it
S4: state shadowed: a part's value hides a project value of the same name → the row says "Used in Back shell instead of the project's 10"
I1: entry: Parameters on the toolbar, or command search
I2: right-click a row: Rename, Move to part or project, Copy, Delete
I3: a change takes effect on Enter or when the field loses focus; one undo reverses it
A1: the list is a table with column headers; each field reads "wall, 2 millimetres, used 10 times"
<!-- file: prose.md -->
The table of every named value the project can use, with the ones it owns at the top.
