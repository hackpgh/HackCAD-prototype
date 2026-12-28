---
id: SCR-WOOD-07.CR-2
target: SCR-WOOD-07
kind: correction
version: pending
date: 2026-12-27
issue: "#80"
summary: "as built (#80): the inlay panel, with drawing files, a gap of one's own and the smallest bit"
pins: [definition@0.12.3]
from: 20fa5fd21697
to: cc2a79402c1c
---

## Clauses

@ E2 edit
~ Insert stock | {+the +}stocks{+ of the project and of the library that are+} at least as thick as the pocket | {+a list, such as +}"Maple 1/8 in"
@ E3 edit
~ Fit | — | "Tight [-(glue-in)",-]{+(glue-in)+} [-"Standard",-]{+·+} [-"Loose"-]{+0.002 in", "Standard · 0.005 in", "Loose · 0.010 in": the word+} with the number per [-side-]{+side,+} [-beside-]{+in+} [-it-]{+the unit of the project+}
@ E4 edit
~ Minimum inside radius | the shape and the bits | {+a value such as +}"1/16 [-in";-]{+in", half of the bit; it is read only, and+} hover shows the bit and the corner it makes
@ E5 replace
- Preview | — | pocket and insert, corners that changed marked
+ Preview | — | the pocket in the face and the insert above it, with rings around the corners that become round; none while a finished step is changed
@ E6 insert after E5
+ Shape | where the shape comes from | "Shape of a sketch" or "Drawing file"; a drawing file has the fields of SCR-MODEL-14.E3 and E9, and the position and angle of SCR-MODEL-14.E5 as numbers
@ E7 insert after E6
+ Picked | the shape or the face that was clicked | its name; before a click the hint below the view asks for it
@ E8 insert after E7
+ Per side | the gap, for a number of one's own | a value; empty means the number of the fit
@ E9 insert after E8
+ Smallest bit | 1/4, 1/8 or 1/16 in | "As large as the shape lets it", or one of the bits
@ S2 edit
~ state too fine: a part of the shape is narrower than the smallest bit → [-marked-]{+the edges it leaves are+} amber, "A 1/8 in bit can't reach [-here"-]{+here."; OK stays on+}
@ S3 insert after S2
+ state no stock: none is as thick as the pocket is deep → the button "Add a stock…" below E2 opens the shelf Sheet goods
@ I1 replace
- entry: select a closed shape on a face ▸ "Inlay"
+ entry: the tool "Inlay" in the woodworking toolbar, then a click on a closed shape of a sketch, or an SVG or DXF file dropped on a flat face
@ I2 edit
~ OK → makes both parts in one {+step; editing the +}step{+ opens the same panel+}
@ A1 replace
- fit choices read their number
+ fit choices read their number, such as "Standard, 0.005 in smaller per side"

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -30,2 +30,4 @@
     Text("Inlay").font(.headline)
+    HStack(spacing: 8) { Text("Shape").frame(width: 92); ComboBox(items: ["Shape of a sketch", "Drawing file"], currentText: "Shape of a sketch").id("E6"); Callout(6) }
+    HStack(spacing: 8) { Text("Picked").frame(width: 92); Text("Compass rose").id("E7"); Callout(7) }
     HStack(spacing: 8) { Text("Pocket depth").frame(width: 92); LineEdit("1/8 in").state(.focused).id("E1"); Callout(1) }
@@ -35,7 +37,8 @@
     VStack(alignment: .leading, spacing: 6) {
-      HStack { RadioButton("Tight (glue-in)"); Spacer(); Text("0.002 in per side").foregroundStyle(.secondary) }
-      HStack { RadioButton("Standard", checked: true); Spacer(); Text("0.005 in per side").foregroundStyle(.secondary) }
-      HStack { RadioButton("Loose"); Spacer(); Text("0.010 in per side").foregroundStyle(.secondary) }
+      RadioButton("Tight (glue-in) · 0.002 in")
+      RadioButton("Standard · 0.005 in", checked: true)
+      RadioButton("Loose · 0.010 in")
     }
     .id("E3")
+    HStack(spacing: 8) { Text("Per side").frame(width: 92); LineEdit("0.005 in").id("E8"); Callout(8) }
     Separator()
@@ -47,2 +50,3 @@
     .id("E4")
+    HStack(spacing: 8) { Text("Smallest bit").frame(width: 92); ComboBox(items: ["As large as the shape lets it", "1/4 in", "1/8 in", "1/16 in"], currentText: "As large as the shape lets it").id("E9"); Callout(9) }
     Spacer()
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 Plain words for the fit, and a picture for the radius (UF-52).
+
+As built (#80) the number of a fit stands behind its word, and four rows were added that the first design lacked: where the shape comes from, what is picked, a gap of one's own and the bit. They stay below the rows that most members need. The library has no thin maple yet; a member who wants it adds it as a stock first.
```
