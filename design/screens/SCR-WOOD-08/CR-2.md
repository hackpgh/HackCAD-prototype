---
id: SCR-WOOD-08.CR-2
target: SCR-WOOD-08
kind: correction
version: pending
date: 2026-12-27
issue: "#81"
summary: "as built (#81): the panel lies below the view and stays open while other tools work; one waste for the project; what to buy stands in the heading of each stock; one sheet at a time with its first three cuts; states for out of date, working, not in the list and no lumber; Save CSV writes the cut list from every tab"
pins: [definition@0.12.3]
from: f40da058b841
to: 75df5f5f40e1
---

## Clauses

@ E1 edit
~ Cut list | parts with the cut process | grouped by [-stock;-]{+stock, the largest part first, with what to buy of the stock in the heading of its group;+} "Part", "Qty", "Thickness", "Width", "Length", "Grain", "Notes"
@ E2 edit
~ Notes | joints | "+1 in tenon, 2 [-ends"-]{+ends"; the length of the row has it already+}
@ E3 edit
~ Rough sizes | — | [-switch;-]{+switch, on the first tab only;+} shows each part{+ of a rough board+} with the extra for milling
@ E4 edit
~ Lumber order | — | per stock: board feet, sheets or pieces; "Waste" with "FAS · 20 %" or "#1 common · 30 %", or a number{+ that the member types; it counts for all rough lumber of the project+}
@ E5 edit
~ Sheet layout | sheets | [-each-]{+one+} sheet{+ at a time,+} with labelled parts, grain lines, {+its measures, the first three cuts dashed and numbered, +}"81 % used"{+ in the line above it; arrows go to the sheet before and the next one+}
@ E6 edit
~ Kerf and Grain | {+the widest +}saw [-profile-]{+the parts were cut with, else 1/8 in+} | [-"1/8-]{+"1/8"+} [-in";-]{+in the unit of the project;+} "Keep grain direction" on; each with a one-line explanation on hover
@ E7 edit
~ Optimise | — | recomputes the [-layout-]{+layout; while it works it reads Cancel and stops it+}
@ E8 replace
- Save CSV, Print | — | buttons
+ Save CSV, Print | — | buttons; Save CSV writes the cut list whichever tab is open, and Print takes the tab that is open
@ S3 edit
~ state no stock: a body is marked cut but has no stock → amber row "Pick a stock"{+ above these parts; a click on it selects them+}
@ S4 insert after S3
+ state out of date: a part, the kerf or the grain setting changed after the layout was made → "Out of date: the parts or settings changed · Optimise" in amber above the old layout, which is drawn paler; it stays until Optimise or until the tab is opened again
@ S5 insert after S4
+ state working: → "Working out the layout…"; the other tabs and the view can be used meanwhile
@ S6 insert after S5
+ state not in the list: parts with a stock that are made in another way, or a part that cannot be computed → a line below the list, "Made another way, not listed: ‹names›" or "Cannot be computed, not listed: ‹names›"
@ S7 insert after S6
+ state no lumber: no part has a stock → "Nothing to buy yet · Give the parts a stock" in the order, and no part from a sheet → "No parts from sheets" in the layout
@ I4 insert after I3
+ the panel stands below the view and stays while other tools are used; its cross or a second click on the tool closes it
@ I5 insert after I4
+ hover → a row says its sizes with decimals, a line of rough lumber its board feet before rounding
@ I6 insert after I5
+ change the waste, the kerf or the grain setting → one undoable step, kept in the project
@ I7 insert after I6
+ Save CSV → asks where; then "Saved as ‹file›" below the tabs, or the reason why not

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -36,3 +36,3 @@
           Spacer()
-          HStack(spacing: 6) { PushButton("Save CSV"); PushButton("Print") }.id("E8"); Callout(8)
+          HStack(spacing: 6) { PushButton("Save CSV"); PushButton("Print") }.id("E8"); Callout(8); Text("✕")
         }
@@ -40,3 +40,3 @@
           TableRow { Text("Part").bold(); Text("Qty").bold(); Text("Thickness").bold(); Text("Width").bold(); Text("Length").bold(); Text("Grain").bold(); HStack(spacing: 6) { Text("Notes").bold(); Callout(2) } }
-          TableRow { Text("Plywood, 3/4 in (birch)").bold(); Text(""); Text(""); Text(""); Text(""); Text(""); Text("") }
+          TableRow { Text("Plywood, 3/4 in (birch) · 1 sheet, 48 × 96 in").bold(); Text(""); Text(""); Text(""); Text(""); Text(""); Text("") }
           TableRow { Text("Side panel"); Text("2"); Text("23/32"); Text("11 1/4"); Text("60"); Text("along the 60 in side"); Text("") }
@@ -44,5 +44,5 @@
           TableRow { Text("Shelf"); Text("4"); Text("23/32"); Text("11 1/4"); Text("35"); Text("along the 35 in side"); Text("") }
-          TableRow { Text("Plywood, 1/4 in").bold(); Text(""); Text(""); Text(""); Text(""); Text(""); Text("") }
+          TableRow { Text("Plywood, 1/4 in · 1 sheet, 48 × 96 in").bold(); Text(""); Text(""); Text(""); Text(""); Text(""); Text("") }
           TableRow { Text("Back panel"); Text("1"); Text("7/32"); Text("35 1/2"); Text("59 1/2"); Text("along the 59 1/2 in side"); Text("") }
-          TableRow { Text("Maple 4/4").bold(); Text(""); Text(""); Text(""); Text(""); Text(""); Text("") }
+          TableRow { Text("Maple 4/4 · 2 board feet").bold(); Text(""); Text(""); Text(""); Text(""); Text(""); Text("") }
           TableRow { Text("Stile"); Text("2"); Text("3/4"); Text("1 1/2"); Text("60"); Text("along the 60 in side"); Text("") }
@@ -77,5 +77,5 @@
       VStack(alignment: .leading, spacing: 10) {
-        HStack(spacing: 8) { Label("Waste"); ComboBox(items: ["FAS · 20 %", "#1 common · 30 %"], currentText: "FAS · 20 %").frame(width: 170) }
+        HStack(spacing: 8) { Label("Waste"); ComboBox(items: ["FAS · 20 %", "#1 common · 30 %"], currentText: "FAS · 20 %").frame(width: 170); Text("for rough lumber").foregroundStyle(.secondary) }
         TableWidget(columns: ["Stock", "To buy", "Parts"],
-                    rows: [["Maple 4/4", "3.2 board feet", "4"], ["Plywood, 3/4 in (birch)", "1 sheet, 48 × 96", "8"], ["Plywood, 1/4 in", "1 sheet, 48 × 96", "1"]])
+                    rows: [["Maple 4/4", "2 board feet", "4"], ["Plywood, 3/4 in (birch)", "1 sheet, 48 × 96 in", "8"], ["Plywood, 1/4 in", "1 sheet, 48 × 96 in", "1"]])
       }
@@ -89,3 +89,3 @@
         Spacer()
-        HStack(spacing: 8) { Label("Kerf"); LineEdit("1/8 in").frame(width: 70); CheckBox("Keep grain direction", checked: true) }.id("E6"); Callout(6)
+        HStack(spacing: 8) { Label("Kerf"); LineEdit("1/8").frame(width: 70); CheckBox("Keep grain direction", checked: true) }.id("E6"); Callout(6)
         Spacer()
@@ -93,4 +93,7 @@
       }
-      HStack(spacing: 8) { Text("Plywood, 3/4 in (birch) · sheet 1 of 1 · 81 % used").bold(); Callout(5) }
+      HStack(spacing: 8) { PushButton("◂"); Text("Plywood, 3/4 in (birch) · sheet 1 of 1 · 81 % used").bold(); PushButton("▸"); Callout(5) }
       Image("SCR-WOOD-08/sheet.svg").resizable().frame(width: 696, height: 354).id("E5")
+      Text("1 · Side panel L · 60 × 11 1/4 · grain along it").foregroundStyle(.secondary)
+      Text("2 · Side panel R · 60 × 11 1/4 · grain along it").foregroundStyle(.secondary)
+      Text("3 · Top · 35 × 11 1/4 · grain along it").foregroundStyle(.secondary)
     }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,5 @@
 Three views of the same parts: what to cut, what to buy, where to cut it.
+
+The panel lies below the view instead of in a window of its own, so that a member sees the part that belongs to a row while the list is open. The lists are read from the model each time; only the waste, the kerf and the grain setting are kept in the project.
+
+There is one waste for all rough lumber of a project. The grade is not a property of the stocks that HackCAD comes with, so a waste of its own for each stock would ask a newcomer the same question several times.
```
