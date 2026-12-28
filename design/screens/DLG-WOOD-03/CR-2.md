---
id: DLG-WOOD-03.CR-2
target: DLG-WOOD-03
kind: correction
version: pending
date: 2026-12-28
issue: "#82"
summary: "as built (#82): the plans exist: Plan set in the bar of Drawing, plans.pdf in Export by process, Print order opens the plans with the exploded sheet, and in the window the number of pages, the keys that move a sheet and the parts that cannot be computed"
pins: [definition@0.12.3]
from: 84e2007e28f7
to: d47c0a42583e
---

## Clauses

@ E1 edit
~ Sheets | — | tick list: "Overall", "Exploded", one per [-part,-]{+part that is cut,+} "Joinery [-details",-]{+details" when there are joints,+} "Cut list", {+and +}"Sheet [-layout";-]{+layout" when there are sheet parts, each with its number of pages;+} ticked ones are [-made-]{+made; equal parts share one sheet+}
@ E3 edit
~ 1:1 templates | curved parts | tick per part, "adds 2 [-pages"-]{+pages"; ticked at first; there only when a part has a curved edge+}
@ E4 replace
- Preview | — | thumbnails in order
+ Preview | — | thumbnails in order, each with the number and the name of its sheet, and the number of pages beside "Preview", such as "9 pages"
@ E5 replace
- Export PDF | — | default button
+ Export PDF | — | default button; asks where to save, and is grey with "Tick a sheet first" while nothing is ticked
@ S2 edit
~ state places to look at: Test fit found something → amber "2 places don't [-fit-]{+fit"+} [-·-]{+with+} [-Look-]{+"Look+} first", {+which closes the window +}and{+ opens Test fit (SCR-WOOD-04);+} export is still allowed
@ S3 insert after S2
+ state parts that cannot be computed: a step of a part has failed → amber "Cannot be computed, no page and not in the cut list: ‹names›"; the other sheets can be exported
@ I2 replace
- drag a thumbnail → changes the order
+ drag a thumbnail, or Alt with an arrow key → changes the order of the sheets; the pages of one sheet stay together
@ I3 edit
~ the last choices are kept for the project{+ when the file is written, as one step of Undo; Cancel keeps nothing+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -39,3 +39,3 @@
     VStack(alignment: .leading, spacing: 10) {
-      HStack(spacing: 8) { Text("Preview").bold(); Callout(4) }
+      HStack(spacing: 8) { Text("Preview").bold(); Text("9 pages").foregroundStyle(.secondary); Callout(4) }
       VStack(alignment: .leading, spacing: 12) {
```
