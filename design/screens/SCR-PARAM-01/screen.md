---
id: SCR-PARAM-01
title: Parameters panel
status: active
version: 0.8.1
rev: 3
area: PARAM
serves: [F-PRM-1, F-PRM-2 (E4 E6 S3 S4)]
satisfies: [F-PRM-1.AC1, F-PRM-1.AC2, F-PRM-1.AC5, F-PRM-2.AC1, F-PRM-2.AC2, F-PRM-2.AC3]
source: [SRC-15#p39, SRC-16#p13, SRC-18#p4, SRC-18#p5, SRC-23#p3, SRC-25#p3, SRC-27#p3]
maturity: draft
hash: 34b507787bce
pins: [definition@0.4.3]
refs: [DLG-PARAM-03, SCR-PARAM-02, SCR-PARAM-03]
---

E1: + Add button | fixed label | opens an empty row in the selected group with the name field focused
E2: Parameter row | name, value field (SCR-PARAM-02), result in project units, and the number of features that use it | Enter accepts and opens the next row; Tab moves between fields
E3: Yes/no row | a name and a Yes / No switch | created by typing yes or no as the value
E4: Scope headings | Project first, then each part that has its own by its name, Printer, Material and Library parts; below the last two a heading per part | only scopes that have values; collapsible; read-only scopes show a lock
E5: Group headings | named by the member, such as System and Bin | drag a row to another group; a group's menu has Rename, Copy set and Remove group
E6: Where it lives link | on printer and material rows: "From Prusa MK4" | opens the printer profile or the stock
E7: Search field | "Find a parameter" | filters by name
E8: Variants tab | beside Values | opens SCR-PARAM-03
E9: Done button | fixed label | closes the panel
E10: Uses list | on hover or on the count: "Width of Sketch 1, Extrude 2 distance" | a click goes to that use
E11: More button | "More ▾" | the menu of I2 for the chosen rows
E12: Paste set button | "Paste set…" | opens DLG-PARAM-03 with the set on the clipboard; when there is none, a red line below the list says "This isn't a set of parameters"
S1: state empty: no project parameters → "No named values yet · Add your main sizes first, like width or wall" and + Add
S2: state error: a formula cannot be worked out → the row is red, with the reason in a line below it; the last good value stays in force
S3: state read-only: printer or material → grey field with a lock; the hover text names where to change it
S4: state shadowed: a part's value hides a project value of the same name → a line below the row says "Used in Back shell instead of the project's 10"
I1: entry: Parameters on the toolbar, or command search
I2: right-click a row, the Menu key or Shift+F10: Rename, Move to ▸ project or a part, Copy set (Ctrl/⌘+C), Paste set (Ctrl/⌘+V), Delete; an entry that cannot be used is disabled and says why
I3: a change takes effect on Enter or when the field loses focus; one undo reverses it
I4: the panel lies over the upper left of the 3D view and never covers the view's own controls; Done, Esc, another tool or a sketch closes it
I5: several rows can be chosen for Copy set; a heading stands for the rows below it; the other entries need one row
A1: the list is a table with column headers; each field reads "wall, 2 millimetres, used 10 times"
