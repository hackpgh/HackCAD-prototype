---
id: SCR-PARAM-01
title: Parameters panel
status: active
version: 0.17.2
rev: 8
area: PARAM
serves: [F-PRM-1, F-PRM-2 (E4 E6 S3 S4)]
satisfies: [F-PRM-1.AC1, F-PRM-1.AC2, F-PRM-1.AC5, F-PRM-2.AC1, F-PRM-2.AC2, F-PRM-2.AC3]
source: [SRC-15#p39, SRC-16#p13, SRC-18#p4, SRC-18#p5, SRC-23#p3, SRC-25#p3, SRC-27#p3]
maturity: draft
hash: bcc8b641d60d
pins: [definition@0.12.3, design@0.17.2]
refs: [DLG-LIB-01, DLG-PARAM-03, SCR-PARAM-02, SCR-PARAM-03, SCR-WOOD-01]
---

E1: + Add button | fixed label | opens an empty row in the selected group with the name field focused; its hover text is "Type a name, Enter, a value, Enter"
E2: Parameter row | name, value field (SCR-PARAM-02), result in project units, and the number of features that use it | Enter in a new row goes from the name to the value, then accepts and opens the next empty row; Enter in another row accepts; Tab goes to the next field or row; only one row has fields at a time, and the field covers Value and Result
E3: Yes/no row | a name and a Yes / No switch | created by typing yes or no as the value
E4: Scope headings | Project first, then each part that has its own by its name, Printer, Material and Library parts; below the last two a heading per part | only scopes that have values; collapsible; read-only scopes show a lock
E5: Group headings | named by the member, such as System and Bin | drag a row to another group, or a heading among the others; a group's menu has Rename, Move up, Move down, Copy set and Remove group
E6: Where it lives link | on printer and material rows: "From Prusa MK4", "From Plywood, 3/4 in (birch)" | that of a stock closes the panel and opens the stock in the properties (SCR-WOOD-01); that of a printer is off, saying that it comes later
E7: Search field | "Find a parameter" | filters by name; with no hit the list says: No name has "rale" in it
E8: Variants tab | beside Values | opens SCR-PARAM-03; always enabled, its tooltip says what variants are; the panel is wider while it is open; Values and Variants always show their whole names: where the search field and + Add have no room beside them, those go in a row of their own below, rather than the tabs scrolling
E9: Done button | fixed label | closes the panel
E10: Uses list | after half a second on the count, or Show uses in the menu: "Width of Sketch 1, Extrude 2 distance" | a click goes to that use
E11: More button | "More ▾" | the menu of I2 for the chosen rows
E12: Paste set button | "Paste set…" | opens DLG-PARAM-03 with the set on the clipboard; when there is none, a red line below the list says "This isn't a set of parameters"
S1: state empty: no project parameters → "No named values yet · Add your main sizes first, like width or wall" and + Add
S2: state error: a formula cannot be worked out → the row is red, with the reason in a line below it; the last good value stays in force
S3: state read-only: printer or material → grey field with a lock; the hover text names where to change it
S4: state shadowed: a part's value hides a project value of the same name → a line below the row says "Used in Back shell instead of the project's 10"
S5: state unfinished: the panel closes, or the project changes, while a row is typed → the text is kept and is there when the panel opens again; when the row itself is gone, a line below the list says "The row is gone. You were typing: wall * 2"
I1: entry: Parameters on the toolbar, or command search
I2: right-click a row, the Menu key or Shift+F10: Rename (F2), Move up, Move down, Show uses ▸, Copy set (Ctrl/⌘+C), Paste set… (Ctrl/⌘+V), Move to ▸ project or a part, Put in group ▸, Add a group…, Remove group, Delete… (Del), Add the Gridfinity set…, Make template… (DLG-LIB-01); an entry that cannot be used is disabled and says why
I3: a change takes effect on Enter or when the field loses focus; one undo reverses it; Esc first closes the suggestions, then leaves the row as it was
I4: the panel lies over the upper left of the 3D view and never covers the view's own controls; Done, Esc, another tool or a sketch closes it
I5: several rows can be chosen for Copy set; a heading stands for the rows below it; Move up, Move down and Put in group take several rows too; the other entries need one row
I6: Put in group ▸ offers the groups, No group and New group…; New group… and Add a group… open a new heading with its name being typed; a group with nothing in it stands only in the list, until another project opens
A1: the list is a table with column headers; each field reads "wall, 2 millimetres, used 10 times"
