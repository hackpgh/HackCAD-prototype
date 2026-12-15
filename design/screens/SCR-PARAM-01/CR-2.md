---
id: SCR-PARAM-01.CR-2
target: SCR-PARAM-01
kind: correction
version: 0.7.1
date: 2026-12-15
issue: "#23"
summary: "as built (#23): scopes, outside values and sets of parameters, with the panel and the paste window"
pins: [definition@0.4.0]
from: 5e4746d81115
to: f7a706ba8620
---

## Clauses

@ E4 edit
~ Scope headings | Project first, then [-Part (one heading per-]{+each+} part that has its [-own),-]{+own by its name,+} Printer, Material and Library [-parts-]{+parts; below the last two a heading per part+} |{+ only scopes that have values;+} collapsible; read-only scopes show a lock
@ E11 insert after E10
+ More button | "More ▾" | the menu of I2 for the chosen rows
@ E12 insert after E11
+ Paste set button | "Paste set…" | opens DLG-PARAM-03 with the set on the clipboard; says so in a line above the buttons when there is none
@ S2 edit
~ state error: a formula cannot be worked out → the row is [-red-]{+red,+} with the [-reason;-]{+reason in a line below it;+} the last good value stays in force
@ S4 edit
~ state shadowed: a part's value hides a project value of the same name → {+a line below +}the row says "Used in Back shell instead of the project's 10"
@ I2 replace
- right-click a row: Rename, Move to part or project, Copy, Delete
+ right-click a row, the Menu key or Shift+F10: Rename, Move to ▸ project or a part, Copy set (Ctrl/⌘+C), Paste set (Ctrl/⌘+V), Delete; an entry that cannot be used is disabled and says why
@ I4 insert after I3
+ the panel lies over the upper left of the 3D view and never covers the view's own controls; Done, Esc, another tool or a sketch closes it
@ I5 insert after I4
+ several rows can be chosen for Copy set; a heading stands for the rows below it; the other entries need one row

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -54,3 +54,3 @@
         HStack(spacing: 8) { ParamRow(name: "magnets", value: "Yes", result: "Yes", uses: "1", yesno: true).id("E3"); Callout(3) }
-        ScopeHead(name: "Part: Bin")
+        ScopeHead(name: "Bin")
         ParamRow(name: "inner_w", value: "units_x * grid - 2 * wall", result: "81.6 mm", uses: "2")
@@ -62,3 +62,3 @@
       }
-      HStack(spacing: 8) { Spacer(); Callout(9); PushButton("Done", default: true).id("E9") }
+      HStack(spacing: 8) { PushButton("More ▾").id("E11"); Callout(11); PushButton("Paste set…").id("E12"); Callout(12); Spacer(); Callout(9); PushButton("Done", default: true).id("E9") }
     } }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 The table of every named value the project can use, with the ones it owns at the top.
+
+As built so far (#23): the list, the headings, moving, copying, pasting and deleting. Adding and editing in the panel, the Yes / No switch, work on groups, the search, the Variants tab and the list of uses to click follow with issue 22. Until then + Add and Rename are disabled and say so, the empty panel says only "No named values yet", and the uses are a hover text. The link to the profile or the stock is disabled until those have a place of their own (issues 48 and 73).
```
