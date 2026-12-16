---
id: SCR-PARAM-01.CR-4
target: SCR-PARAM-01
kind: correction
version: 0.8.6
date: 2026-12-16
issue: "#22"
summary: "as built (#22): keys of a new row, order and groups in the menu, what stays when the panel closes; only Variants and the links to profiles still wait"
pins: [definition@0.4.3]
from: 34b507787bce
to: 0e551af84800
---

## Clauses

@ E1 edit
~ + Add button | fixed label | opens an empty row in the selected group with the name field [-focused-]{+focused; its hover text is "Type a name, Enter, a value, Enter"+}
@ E2 edit
~ Parameter row | name, value field (SCR-PARAM-02), result in project units, and the number of features that use it | Enter {+in a new row goes from the name to the value, then +}accepts and opens the next {+empty +}row;{+ Enter in another row accepts;+} Tab [-moves-]{+goes+} [-between-]{+to the next field or row; only one row has+} fields{+ at a time, and the field covers Value and Result+}
@ E5 edit
~ Group headings | named by the member, such as System and Bin | drag a row to another [-group;-]{+group, or a heading among the others;+} a group's menu has Rename, {+Move up, Move down, +}Copy set and Remove group
@ E7 edit
~ Search field | "Find a parameter" | filters by {+name; with no hit the list says: No +}name{+ has "rale" in it+}
@ E8 edit
~ Variants tab | beside Values | opens [-SCR-PARAM-03-]{+SCR-PARAM-03; disabled with the reason until there are variants+}
@ E10 edit
~ Uses list | [-on-]{+after+} [-hover-]{+half+} [-or-]{+a second+} on the [-count:-]{+count, or Show uses in the menu:+} "Width of Sketch 1, Extrude 2 distance" | a click goes to that use
@ S5 insert after S4
+ state unfinished: the panel closes, or the project changes, while a row is typed → the text is kept and is there when the panel opens again; when the row itself is gone, a line below the list says "The row is gone. You were typing: wall * 2"
@ I2 edit
~ right-click a row, the Menu key or Shift+F10: [-Rename,-]{+Rename (F2), Move up, Move down, Show uses ▸, Copy set (Ctrl/⌘+C), Paste set… (Ctrl/⌘+V),+} Move to ▸ project or a part, [-Copy-]{+Put+} [-set-]{+in+} [-(Ctrl/⌘+C),-]{+group+} [-Paste-]{+▸,+} [-set-]{+Add+} [-(Ctrl/⌘+V),-]{+a+} [-Delete;-]{+group…, Remove group, Delete… (Del);+} an entry that cannot be used is disabled and says why
@ I3 edit
~ a change takes effect on Enter or when the field loses focus; one undo reverses {+it; Esc first closes the suggestions, then leaves the row as +}it{+ was+}
@ I5 edit
~ several rows can be chosen for Copy set; a heading stands for the rows below it; {+Move up, Move down and Put in group take several rows too; +}the other entries need one row
@ I6 insert after I5
+ Put in group ▸ offers the groups, No group and New group…; New group… and Add a group… open a new heading with its name being typed; a group with nothing in it stands only in the list, until another project opens

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,4 @@
 
-As built so far (#23): the list, the headings, moving, copying, pasting and deleting. Adding and editing in the panel, the Yes / No switch, work on groups, the search, the Variants tab and the list of uses to click follow with issue 22. Until then + Add and Rename are disabled and say so, the empty panel says only "No named values yet", and the uses are a hover text. The link to the profile or the stock is disabled until those have a place of their own (issues 48 and 73).
+Built so far (#22, #23): everything but the Variants tab, which is disabled and says that variants come in a later version, and the link to the profile or the stock, which is disabled until those have a place of their own (issues 48 and 73).
+
+A row with a wrong formula says why on Enter or on leaving it, not at every key, so a beginner is not told off in the middle of a word.
```
